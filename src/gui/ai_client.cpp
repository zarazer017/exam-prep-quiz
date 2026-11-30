// ai_client.cpp
// Talks to the Claude API over HTTPS with the libcurl library.
// Request:  POST https://api.anthropic.com/v1/messages  (JSON)
// Response: JSON; we take the text blocks of "content" and "stop_reason".
//
// Written with help from an AI assistant (Claude, by Anthropic).

#include "ai_client.h"

#include <curl/curl.h>
#include <cstdlib>
#include <cstdio>
#include <fstream>

using namespace std;

static const char* API_URL = "https://api.anthropic.com/v1/messages";
static const char* MODEL = "claude-opus-5-5";

// ---------------------------------------------------------------------
// API key
// ---------------------------------------------------------------------

static string trim(const string& s) {
    size_t a = s.find_first_not_of(" \t\r\n");
    if (a == string::npos) return "";
    size_t b = s.find_last_not_of(" \t\r\n");
    return s.substr(a, b - a + 1);
}

string findApiKey() {
    const char* env = getenv("ANTHROPIC_API_KEY");
    if (env != NULL && trim(env) != "") {
        return trim(env);
    }
    const char* home = getenv("HOME");
    if (home == NULL) return "";
    ifstream in((string(home) + "/.config/discipline/api_key").c_str());
    string key;
    getline(in, key);
    return trim(key);
}

// ---------------------------------------------------------------------
// Very small JSON helpers (only what this request needs)
// ---------------------------------------------------------------------

// Puts a C++ string inside quotes and escapes special characters.
static string jsonString(const string& s) {
    string out = "\"";
    for (size_t i = 0; i < s.size(); i++) {
        unsigned char c = s[i];
        if (c == '"')       out += "\\\"";
        else if (c == '\\') out += "\\\\";
        else if (c == '\n') out += "\\n";
        else if (c == '\r') out += "\\r";
        else if (c == '\t') out += "\\t";
        else if (c < 0x20) {
            char buf[8];
            snprintf(buf, sizeof(buf), "\\u%04x", c);
            out += buf;
        } else {
            out += (char)c;
        }
    }
    return out + "\"";
}

// Adds one Unicode code point to "out" in UTF-8.
static void appendUtf8(string& out, unsigned long cp) {
    if (cp < 0x80) {
        out += (char)cp;
    } else if (cp < 0x800) {
        out += (char)(0xC0 | (cp >> 6));
        out += (char)(0x80 | (cp & 0x3F));
    } else if (cp < 0x10000) {
        out += (char)(0xE0 | (cp >> 12));
        out += (char)(0x80 | ((cp >> 6) & 0x3F));
        out += (char)(0x80 | (cp & 0x3F));
    } else {
        out += (char)(0xF0 | (cp >> 18));
        out += (char)(0x80 | ((cp >> 12) & 0x3F));
        out += (char)(0x80 | ((cp >> 6) & 0x3F));
        out += (char)(0x80 | (cp & 0x3F));
    }
}

// Reads a JSON string that starts at json[pos] (the opening quote).
// Moves pos past the closing quote.
static string readJsonString(const string& json, size_t& pos) {
    string out;
    pos++;                                   // skip opening quote
    while (pos < json.size() && json[pos] != '"') {
        char c = json[pos];
        if (c == '\\' && pos + 1 < json.size()) {
            char e = json[pos + 1];
            pos += 2;
            if (e == 'n') out += '\n';
            else if (e == 't') out += '\t';
            else if (e == 'r') out += '\r';
            else if (e == 'b' || e == 'f') { /* ignore */ }
            else if (e == 'u' && pos + 4 <= json.size()) {
                unsigned long cp = strtoul(json.substr(pos, 4).c_str(), NULL, 16);
                pos += 4;
                // surrogate pair (emoji and other rare characters)
                if (cp >= 0xD800 && cp <= 0xDBFF && pos + 6 <= json.size() &&
                    json[pos] == '\\' && json[pos + 1] == 'u') {
                    unsigned long low = strtoul(json.substr(pos + 2, 4).c_str(), NULL, 16);
                    pos += 6;
                    cp = 0x10000 + ((cp - 0xD800) << 10) + (low - 0xDC00);
                }
                appendUtf8(out, cp);
            } else {
                out += e;                    // \" \\ \/
            }
        } else {
            out += c;
            pos++;
        }
    }
    pos++;                                   // skip closing quote
    return out;
}

// Walks through the response. Every "key": "string value" pair is checked:
//   "text"        -> part of the answer (only text blocks have this key)
//   "stop_reason" -> why the model stopped
//   "message"     -> error message (when the API returns an error)
static void parseResponse(const string& json, string& text,
                          string& stopReason, string& errorMessage) {
    size_t pos = 0;
    while (pos < json.size()) {
        if (json[pos] != '"') {
            pos++;
            continue;
        }
        string s = readJsonString(json, pos);
        size_t p = pos;
        while (p < json.size() && (json[p] == ' ' || json[p] == '\n' ||
                                   json[p] == '\t' || json[p] == '\r')) p++;
        if (p >= json.size() || json[p] != ':') {
            continue;                        // it was a value, not a key
        }
        p++;
        while (p < json.size() && (json[p] == ' ' || json[p] == '\n' ||
                                   json[p] == '\t' || json[p] == '\r')) p++;
        if (p < json.size() && json[p] == '"') {
            string value = readJsonString(json, p);
            if (s == "text") text += value;
            else if (s == "stop_reason") stopReason = value;
            else if (s == "message") errorMessage = value;
        }
        pos = p;
    }
}

// ---------------------------------------------------------------------
// HTTP request
// ---------------------------------------------------------------------

// libcurl calls this for every piece of the response.
static size_t collect(char* data, size_t size, size_t count, void* userp) {
    ((string*)userp)->append(data, size * count);
    return size * count;
}

bool askClaude(const string& apiKey, const string& topicTitle,
               const string& lectureText, const string& question,
               string& answer) {
    if (apiKey.empty()) {
        answer = "No API key found.";
        return false;
    }

    string system =
        "You are a friendly physics tutor for first-year engineering students. "
        "Explain in simple, plain English with short sentences and everyday "
        "examples. Base your answer on the lecture notes the student gives you. "
        "If the question goes beyond those notes, say so clearly. "
        "If you are not sure about something, say that you are not sure. "
        "Write plain text only, without Markdown symbols such as #, ** or "
        "tables, because the answer is shown in a simple text box. "
        "Write formulas the way they look in a notebook, using Unicode symbols "
        "such as x₀, v², ½, √, π, Δ, θ, ω, ε₀, μ₀ and ·, not LaTeX and not ^ or *.";

    string userText = "Topic: " + topicTitle + "\n\nLecture notes:\n" + lectureText + "\n\n";
    if (question.empty()) {
        userText += "Make a short, easy-to-understand summary of this topic "
                    "(a conspectus) for exam preparation. End with the 5 most "
                    "important formulas or facts to remember.";
    } else {
        userText += "My question: " + question;
    }

    string body = string("{")
        + "\"model\":" + jsonString(MODEL) + ","
        + "\"max_tokens\":8000,"
        + "\"fallbacks\":\"default\","
        + "\"output_config\":{\"effort\":\"low\"},"
        + "\"system\":" + jsonString(system) + ","
        + "\"messages\":[{\"role\":\"user\",\"content\":" + jsonString(userText) + "}]"
        + "}";

    CURL* curl = curl_easy_init();
    if (curl == NULL) {
        answer = "Could not start the network library (libcurl).";
        return false;
    }
    string response;
    struct curl_slist* headers = NULL;
    headers = curl_slist_append(headers, "content-type: application/json");
    headers = curl_slist_append(headers, ("x-api-key: " + apiKey).c_str());
    headers = curl_slist_append(headers, "anthropic-version: 2026-10-21");
    // If the model declines, the server retries on a recommended fallback model.
    headers = curl_slist_append(headers, "anthropic-beta: server-side-fallback-2026-07-01");

    curl_easy_setopt(curl, CURLOPT_URL, API_URL);
    curl_easy_setopt(curl, CURLOPT_HTTPHEADER, headers);
    curl_easy_setopt(curl, CURLOPT_POSTFIELDS, body.c_str());
    curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION, collect);
    curl_easy_setopt(curl, CURLOPT_WRITEDATA, &response);
    curl_easy_setopt(curl, CURLOPT_TIMEOUT, 180L);

    CURLcode result = curl_easy_perform(curl);
    long httpCode = 0;
    curl_easy_getinfo(curl, CURLINFO_RESPONSE_CODE, &httpCode);
    curl_slist_free_all(headers);
    curl_easy_cleanup(curl);

    if (result != CURLE_OK) {
        answer = string("Network error: ") + curl_easy_strerror(result)
               + "\nCheck your internet connection.";
        return false;
    }

    string text, stopReason, errorMessage;
    parseResponse(response, text, stopReason, errorMessage);

    if (httpCode != 200) {
        answer = "The AI service returned an error (HTTP " + to_string(httpCode) + ").\n";
        if (httpCode == 401) answer += "The API key is not valid.\n";
        if (!errorMessage.empty()) answer += errorMessage + "\n";
        return false;
    }
    if (stopReason == "refusal") {
        answer = "The AI declined to answer this question. Try asking it differently.";
        return false;
    }
    if (text.empty()) {
        answer = "The AI returned an empty answer. Please try again.";
        return false;
    }
    answer = text;
    if (stopReason == "max_tokens") {
        answer += "\n\n(The answer was cut because it was too long.)";
    }
    return true;
}
