# make_figures.py
# Draws the small pictures shown next to the Learn pages (window version).
# Run once:  python3 tools/make_figures.py   (needs matplotlib and numpy)
# Output: data/physics/figures/*.png (330 x 410 pixels, dark theme)
#
# Written with help from an AI assistant (Claude, by Anthropic).

import os
import numpy as np
import matplotlib
matplotlib.use("Agg")
import matplotlib.pyplot as plt
from matplotlib.patches import FancyArrowPatch, Rectangle, Circle, Polygon

OUT = os.path.join(os.path.dirname(__file__), "..", "data", "physics", "figures")
os.makedirs(OUT, exist_ok=True)

BG, TXT, MUTED = "#182448", "#F0F4FC", "#96A2BE"
GREEN, CYAN, PINK, YELLOW, PURPLE, BLUE, RED = (
    "#86EFAC", "#67E8F9", "#F9A8D4", "#FDE078", "#C494FF", "#7AA2FF", "#F87171")

plt.rcParams.update({
    "font.size": 10, "text.color": TXT, "axes.labelcolor": TXT,
    "xtick.color": MUTED, "ytick.color": MUTED, "axes.edgecolor": MUTED,
    "mathtext.fontset": "dejavuserif", "axes.facecolor": BG,
    "figure.facecolor": BG, "savefig.facecolor": BG, "legend.frameon": False,
})


def new(title, axis=True):
    fig = plt.figure(figsize=(3.3, 4.1), dpi=100)
    ax = fig.add_axes([0.18, 0.39, 0.76, 0.49])
    fig.text(0.5, 0.95, title, ha="center", va="top", fontsize=12,
             fontweight="bold", color=TXT)
    if not axis:
        ax.axis("off")
    else:
        for s in ("top", "right"):
            ax.spines[s].set_visible(False)
    return fig, ax


def save(fig, name, *formulas):
    y = 0.20
    for f in formulas:
        fig.text(0.5, y, f, ha="center", va="center", fontsize=13, color=YELLOW)
        y -= 0.10
    fig.savefig(os.path.join(OUT, name + ".png"))
    plt.close(fig)


def arrow(ax, x0, y0, x1, y1, color, label=None, lx=0, ly=0, lw=2.2):
    ax.add_patch(FancyArrowPatch((x0, y0), (x1, y1), arrowstyle="-|>",
                                 mutation_scale=14, color=color, lw=lw))
    if label:
        ax.text(x1 + lx, y1 + ly, label, color=color, fontsize=12,
                ha="center", va="center")


def box_axes(ax, xr, yr):
    ax.set_xlim(*xr)
    ax.set_ylim(*yr)
    ax.set_aspect("equal")
    ax.axis("off")


# ======================= Week 1: units, vectors, kinematics ==========
fig, ax = new("Check the units", axis=False)
box_axes(ax, (0, 10), (0, 10))
ax.plot([5, 7.2], [9.5, 3.2], color=MUTED, lw=1.5)
ax.plot([3, 7], [9.5, 9.5], color=TXT, lw=3)
ax.add_patch(Circle((7.2, 3.0), 0.6, color=CYAN))
ax.text(5.4, 6.2, "$L$", fontsize=14, color=TXT)
ax.text(5, 1.0, r"$[\sqrt{L/g}]=\sqrt{\frac{\mathrm{m}}{\mathrm{m/s^2}}}=\mathrm{s}$",
        ha="center", fontsize=13, color=GREEN)
save(fig, "t14_units", r"$T = 2\pi\sqrt{L/g}$")

fig, ax = new("Adding vectors")
ax.set_xlim(-1.5, 4)
ax.set_ylim(-0.5, 7)
ax.set_aspect("equal")
ax.grid(color="#2A3A6A", lw=0.6)
arrow(ax, 0, 0, 3, 4, CYAN, r"$\vec A$", -0.5, -0.6)
arrow(ax, 3, 4, 2, 6, PINK, r"$\vec B$", 0.6, -0.4)
arrow(ax, 0, 0, 2, 6, YELLOW, r"$\vec A+\vec B$", -1.2, -0.6)
save(fig, "t14_vectors", r"$\vec A+\vec B=(A_x+B_x,\;A_y+B_y)$",
     r"$(3,4)+(-1,2)=(2,6)$")

fig, ax = new("Motion with a = −1 m/s²")
t = np.linspace(0, 5, 200)
ax.plot(t, 2 + 3 * t - 0.5 * t ** 2, color=CYAN, lw=2.2, label="x(t), m")
ax.plot(t, 3 - t, color=PINK, lw=2.2, label="v(t), m/s")
ax.axhline(0, color=MUTED, lw=0.8)
ax.plot([2], [6], "o", color=YELLOW)
ax.annotate("t = 2 s: x = 6 m", (2, 6), (2.3, 3.0), color=YELLOW,
            arrowprops=dict(arrowstyle="->", color=YELLOW))
ax.set_xlabel("t, s")
ax.legend(loc="lower left", fontsize=9)
save(fig, "t14_kinematics", r"$x = x_0 + v_0t + \frac{1}{2}at^2$",
     r"$v = v_0 + at$")

fig, ax = new("Slope from data")
t = np.linspace(0, 2, 200)
ax.plot(t, t ** 2, color=CYAN, lw=2.2, label="x = t²")
dt = 0.5
ax.plot([1, 1 + dt], [1, (1 + dt) ** 2], "o--", color=PINK, label="forward")
ax.plot([1 - dt, 1 + dt], [(1 - dt) ** 2, (1 + dt) ** 2], "o--", color=YELLOW,
        label="centred")
ax.plot([0.4, 1.6], [1 - 2 * 0.6, 1 + 2 * 0.6], color=GREEN, lw=1.2,
        label="true slope = 2")
ax.set_xlabel("t")
ax.legend(fontsize=8, loc="upper left")
save(fig, "t14_derivative", r"$v_n \approx \frac{x_{n+1}-x_{n-1}}{2\,\Delta t}$")

fig, ax = new("Error vs time step")
dt = np.logspace(-8, -1, 200)
trunc, rnd = dt, 1e-12 / dt
ax.loglog(dt, trunc, color=PINK, lw=1.5, ls="--", label="grid error")
ax.loglog(dt, rnd, color=CYAN, lw=1.5, ls="--", label="round-off")
ax.loglog(dt, trunc + rnd, color=YELLOW, lw=2.4, label="total")
ax.set_xlabel("Δt (smaller →)")
ax.set_ylabel("error")
ax.invert_xaxis()
ax.legend(fontsize=8)
save(fig, "t14_errors", r"smallest $\Delta t$ is not best")

# ======================= Week 2: forces, energy, momentum ============
fig, ax = new("Newton's 3rd law", axis=False)
box_axes(ax, (0, 10), (0, 10))
ax.add_patch(Rectangle((1, 4), 3, 3, color=CYAN))
ax.add_patch(Rectangle((4, 4), 3, 3, color=PINK))
ax.text(2.5, 5.5, "A", color=BG, fontsize=16, ha="center", va="center", weight="bold")
ax.text(5.5, 5.5, "B", color=BG, fontsize=16, ha="center", va="center", weight="bold")
arrow(ax, 5.5, 8, 8.5, 8, YELLOW, r"$\vec F_{AB}$", 0, 0.8)
arrow(ax, 2.5, 3, -0.5 + 1, 3, GREEN, r"$\vec F_{BA}$", 0.2, -0.8)
ax.text(5, 1, "equal size, opposite,\non DIFFERENT bodies", ha="center",
        color=MUTED, fontsize=10)
save(fig, "t1_newton", r"$\sum \vec F = m\vec a$", r"$\vec p = m\vec v$")

fig, ax = new("Block on an incline", axis=False)
box_axes(ax, (0, 10), (0, 9))
th = np.radians(30)
ax.add_patch(Polygon([[0.5, 1], [9.5, 1], [9.5, 1 + 9 * np.tan(th)]], color="#2A3A6A"))
cx, cy = 5.5, 1 + 5 * np.tan(th)
c, s = np.cos(th), np.sin(th)
blk = Polygon([[cx - c + 0.5 * s * -1, cy - s - 0.5 * c * -1]], color=CYAN)
ax.add_patch(Polygon([[cx - 0.9 * c + 0.0, cy - 0.9 * s - 0.0 - 0.9 * c * 0],
                      [cx + 0.9 * c, cy + 0.9 * s - 0],
                      [cx + 0.9 * c - 1.4 * s, cy + 0.9 * s + 1.4 * c],
                      [cx - 0.9 * c - 1.4 * s, cy - 0.9 * s + 1.4 * c]], color=CYAN))
mx, my = cx - 0.7 * s, cy + 0.7 * c
arrow(ax, mx, my, mx, my - 2.8, YELLOW, r"$mg$", 0.6, 0)
arrow(ax, mx, my, mx - 2.4 * s, my + 2.4 * c, GREEN, r"$N$", -0.4, 0.3)
arrow(ax, mx, my, mx + 2.2 * c, my + 2.2 * s, PINK, r"$f$", 0.3, 0.3)
ax.text(1.8, 1.25, r"$\theta$", color=TXT, fontsize=13)
save(fig, "t1_incline", r"$a = g(\sin\theta - \mu_k\cos\theta)$")

fig, ax = new("Energy changes form")
x = np.linspace(-1, 1, 200)
ax.plot(x, 0.5 * x ** 2, color=CYAN, lw=2.2, label="U = ½kx²")
ax.plot(x, 0.5 - 0.5 * x ** 2, color=PINK, lw=2.2, label="K")
ax.axhline(0.5, color=YELLOW, lw=2, ls="--", label="E = K + U")
ax.set_xlabel("x / A")
ax.set_ylim(0, 0.8)
ax.legend(fontsize=8, loc="upper center", ncol=3)
save(fig, "t1_energy", r"$W_{net} = \Delta K,\;\;K=\frac{1}{2}mv^2$",
     r"$v_f = \frac{m_1u_1+m_2u_2}{m_1+m_2}$")


def oscillator(method, n=400, dt=0.1):
    x, v, xs, vs = 1.0, 0.0, [], []
    for _ in range(n):
        xs.append(x)
        vs.append(v)
        if method == "euler":
            x, v = x + v * dt, v - x * dt
        else:
            a = -x
            x = x + v * dt + 0.5 * a * dt * dt
            v = v + 0.5 * (a - x) * dt
    return np.array(xs), np.array(vs)


fig, ax = new("Spring in phase space")
xe, ve = oscillator("euler", 120)
xv, vv = oscillator("verlet")
ax.plot(xe, ve, color=PINK, lw=1.2, label="Euler (energy grows)")
ax.plot(xv, vv, color=GREEN, lw=2.2, label="Verlet")
ax.set_aspect("equal")
ax.set_xlabel("x")
ax.set_ylabel("v")
ax.set_ylim(-2.3, 3.6)
ax.legend(fontsize=8, loc="upper center")
save(fig, "t1_euler", r"$x_{new} = x + v\,\Delta t$")

fig, ax = new("Check: halve Δt")
t = np.linspace(0, 10, 400)
ax.plot(t, np.cos(t), color=YELLOW, lw=3, label="exact")
for dt, col in ((0.5, PINK), (0.25, CYAN)):
    n = int(10 / dt) + 1
    xs, vs = oscillator("verlet", n, dt)
    ax.plot(np.arange(n) * dt, xs, "o-", ms=2.5, lw=1, color=col, label=f"Δt = {dt}")
ax.set_xlabel("t")
ax.set_ylim(-1.2, 1.9)
ax.legend(fontsize=8, loc="upper center", ncol=3)
save(fig, "t1_validate", r"$x(t) = A\cos(\omega t+\varphi)$", r"$\omega=\sqrt{k/m}$")

# ======================= Week 3: equilibrium ==========================
fig, ax = new("Forces cancel", axis=False)
box_axes(ax, (0, 10), (0, 10))
ax.add_patch(Rectangle((4, 4), 2, 2, color=CYAN))
arrow(ax, 5, 6, 5, 9, GREEN, r"$T$", 0.6, -0.4)
arrow(ax, 5, 4, 5, 1, YELLOW, r"$mg$", 0.8, 0.4)
arrow(ax, 6, 5, 9, 5, PINK, r"$F$", 0, 0.6)
arrow(ax, 4, 5, 1, 5, PURPLE, r"$f$", 0, 0.6)
save(fig, "t2_equilibrium", r"$\sum F_x = 0,\;\;\sum F_y = 0$")

fig, ax = new("Wrecking ball", axis=False)
box_axes(ax, (0, 10), (0, 10))
bx, by = 6, 4
ax.plot([0.5, bx], [by, by], color=CYAN, lw=2)
tx = bx + 4.5 * np.tan(np.radians(40)) * 0.9
ax.plot([bx, bx + 3.4], [by, by + 4.05], color=PINK, lw=2)
ax.plot([bx, bx], [by, by + 4], color=MUTED, lw=1, ls=":")
ax.text(bx + 0.35, by + 2.0, "40°", color=TXT, fontsize=11)
ax.add_patch(Circle((bx, by), 0.6, color=YELLOW))
ax.text(2.0, by + 0.4, r"$T_A$", color=CYAN, fontsize=13)
ax.text(bx + 1.0, by + 3.4, r"$T_B$", color=PINK, fontsize=13)
arrow(ax, bx, by - 0.7, bx, by - 3.2, GREEN, r"$mg$", 0.9, 0.3)
save(fig, "t2_wrecking", r"$T_B\cos 40^\circ = mg$", r"$T_A = T_B\sin 40^\circ$")

fig, ax = new("Box on a ramp", axis=False)
box_axes(ax, (0, 10), (0, 9))
th = np.radians(25)
c, s = np.cos(th), np.sin(th)
ax.add_patch(Polygon([[0.5, 1], [9.5, 1], [9.5, 1 + 9 * np.tan(th)]], color="#2A3A6A"))
cx, cy = 5.5, 1 + 5 * np.tan(th)
ax.add_patch(Polygon([[cx - c, cy - s], [cx + c, cy + s],
                      [cx + c - 1.4 * s, cy + s + 1.4 * c],
                      [cx - c - 1.4 * s, cy - s + 1.4 * c]], color=CYAN))
mx, my = cx - 0.7 * s, cy + 0.7 * c
arrow(ax, mx, my, mx, my - 2.8, YELLOW, r"$mg$", 0.6, 0)
arrow(ax, mx, my, mx - 2.4 * s, my + 2.4 * c, GREEN, r"$N$", -0.4, 0.3)
arrow(ax, mx, my, mx + 2.2 * c, my + 2.2 * s, PINK, r"$f$", 0.3, 0.3)
ax.text(1.6, 1.2, r"$\alpha$", color=TXT, fontsize=13)
save(fig, "t2_ramp", r"$N = mg\cos\alpha$", r"$f = \mu_k N,\;\;f_s \leq \mu_s N$")

# ======================= Week 4: oscillations, DFT ===================
fig, ax = new("Simple harmonic motion")
t = np.linspace(0, 3, 400)
ax.plot(t, np.cos(2 * np.pi * t / 1.57 * 1.57), color=CYAN, lw=2.2)
ax.axhline(0, color=MUTED, lw=0.8)
ax.annotate("", (0, 1.15), (1, 1.15), arrowprops=dict(arrowstyle="<->", color=PINK))
ax.text(0.5, 1.22, "T", color=PINK, ha="center", fontsize=12)
ax.annotate("", (1.5, 0), (1.5, -1), arrowprops=dict(arrowstyle="<->", color=YELLOW))
ax.text(1.6, -0.55, "A", color=YELLOW, fontsize=12)
ax.set_ylim(-1.3, 1.45)
ax.set_xlabel("t / T")
save(fig, "t3_shm", r"$x(t) = A\cos(\omega t + \varphi)$", r"$\omega = 2\pi f = 2\pi/T$")

fig, ax = new("Mass sets the period")
m = np.linspace(0.1, 4, 200)
ax.plot(m, 2 * np.pi * np.sqrt(m / 8.0), color=CYAN, lw=2.2)
for mm, col in ((0.5, YELLOW), (2.0, PINK)):
    T = 2 * np.pi * np.sqrt(mm / 8.0)
    ax.plot([mm], [T], "o", color=col)
    ax.text(mm + 0.1, T - 0.35, f"m={mm} kg\nT={T:.2f} s", color=col, fontsize=9)
ax.set_xlabel("m, kg (k = 8 N/m)")
ax.set_ylabel("T, s")
save(fig, "t3_period", r"$T_0 = 2\pi\sqrt{m/k}$", r"$\omega_0=\sqrt{k/m}$")

fig, ax = new("Damping")
t = np.linspace(0, 6, 400)
w = 2 * np.pi
for z, col, lab in ((0.1, CYAN, "under, ζ<1"), (1.0, YELLOW, "critical, ζ=1"),
                    (2.0, PINK, "over, ζ>1")):
    if z < 1:
        x = np.exp(-z * w * t) * np.cos(w * np.sqrt(1 - z * z) * t)
    elif z == 1:
        x = (1 + w * t) * np.exp(-w * t)
    else:
        r1 = -w * (z - np.sqrt(z * z - 1))
        r2 = -w * (z + np.sqrt(z * z - 1))
        x = (r2 * np.exp(r1 * t) - r1 * np.exp(r2 * t)) / (r2 - r1)
    ax.plot(t, x, color=col, lw=2, label=lab)
ax.axhline(0, color=MUTED, lw=0.8)
ax.set_xlabel("t / T₀")
ax.legend(fontsize=8)
save(fig, "t3_damping", r"$m\ddot x + b\dot x + kx = 0$", r"$\zeta = \gamma/\omega_0$")

fig, ax = new("Aliasing")
t = np.linspace(0, 1, 800)
ts = np.arange(0, 1.0001, 0.1)
ax.plot(t, np.cos(2 * np.pi * 8 * t), color=CYAN, lw=1, label="8 Hz")
ax.plot(t, np.cos(2 * np.pi * 2 * t), color=PINK, lw=2, ls="--", label="2 Hz")
ax.plot(ts, np.cos(2 * np.pi * 8 * ts), "o", color=YELLOW, ms=7, label="samples")
ax.set_xlabel("t, s   (fₛ = 10 samples/s)")
ax.set_ylim(-1.2, 1.9)
ax.legend(fontsize=8, ncol=3, loc="upper center")
save(fig, "t3_alias", r"$f_s > 2f_{max}$", r"$f_N = f_s/2$")

fig, ax = new("DFT: which frequencies?")
fs, N = 100, 500
tt = np.arange(N) / fs
sig = 1.0 * np.cos(2 * np.pi * 5 * tt) + 0.5 * np.cos(2 * np.pi * 12 * tt)
X = np.abs(np.fft.rfft(sig)) * 2 / N
f = np.arange(len(X)) * fs / N
ax.vlines(f, 0, X, color=CYAN, lw=1.5)
ax.set_xlim(0, 20)
ax.set_xlabel("f, Hz   (Δf = fₛ/N = 0.2 Hz)")
ax.set_ylabel("amplitude")
ax.text(5.5, 0.95, "5 Hz", color=YELLOW)
ax.text(12.5, 0.48, "12 Hz", color=YELLOW)
save(fig, "t3_dft", r"$f_k = k\,f_s/N$", r"$\Delta f = 1/T_{rec}$")

# ======================= Week 5: waves ===============================
fig, ax = new("A travelling wave")
x = np.linspace(0, 2, 400)
ax.plot(x, np.sin(2 * np.pi * x / 0.8), color=CYAN, lw=2.2, label="t = 0")
ax.plot(x, np.sin(2 * np.pi * (x - 0.1) / 0.8), color=PINK, lw=1.5, ls="--",
        label="a bit later")
ax.annotate("", (0.2, 1.15), (1.0, 1.15), arrowprops=dict(arrowstyle="<->", color=YELLOW))
ax.text(0.6, 1.22, "λ", color=YELLOW, ha="center", fontsize=13)
arrow(ax, 1.3, -1.3, 1.8, -1.3, GREEN, "v", 0.15, 0)
ax.set_ylim(-1.5, 1.5)
ax.set_xlabel("x, m")
ax.legend(fontsize=8, loc="lower left")
save(fig, "t4_wave", r"$y = A\sin(kx - \omega t)$", r"$v = \lambda f = \omega/k$")

fig, ax = new("String wave speed")
F = np.linspace(1, 100, 200)
for mu, col in ((0.01, CYAN), (0.04, PINK)):
    ax.plot(F, np.sqrt(F / mu), color=col, lw=2.2, label=f"μ = {mu} kg/m")
ax.set_xlabel("tension F, N")
ax.set_ylabel("v, m/s")
ax.legend(fontsize=8)
save(fig, "t4_speed", r"$\frac{\partial^2 y}{\partial t^2} = v^2\frac{\partial^2 y}{\partial x^2}$",
     r"$v = \sqrt{F/\mu}$")

fig, ax = new("Standing waves")
x = np.linspace(0, 1, 300)
for n, col, off in ((1, CYAN, 4), (2, PINK, 2), (3, YELLOW, 0)):
    ax.plot(x, off + 0.8 * np.sin(n * np.pi * x), color=col, lw=2)
    ax.plot(x, off - 0.8 * np.sin(n * np.pi * x), color=col, lw=1, ls="--")
    ax.text(1.03, off, f"n={n}", color=col, va="center")
ax.set_yticks([])
ax.set_xlabel("x / L")
save(fig, "t4_standing", r"$f_n = \frac{nv}{2L}$", r"$\lambda_n = 2L/n$")

fig, ax = new("Reflection at the end")
x = np.linspace(0, 10, 400)
pulse = lambda c: np.exp(-((x - c) ** 2) / 0.4)
ax.plot(x, 3 + pulse(4), color=CYAN, lw=2)
ax.plot(x, 3 - pulse(6.5), color=PINK, lw=2)
ax.text(0.1, 4.2, "fixed end: comes back upside down", color=TXT, fontsize=8.5)
ax.plot(x, pulse(4) - 0.2, color=CYAN, lw=2)
ax.plot(x, pulse(6.5) - 0.2, color=GREEN, lw=2)
ax.text(0.1, 1.15, "free end: same way up", color=TXT, fontsize=8.5)
ax.axvline(10, color=MUTED, lw=3)
ax.set_yticks([])
ax.set_xticks([])
save(fig, "t4_reflect", r"$r = \frac{Z_1-Z_2}{Z_1+Z_2}$", r"$\sin\theta_1/v_1 = \sin\theta_2/v_2$")

fig, ax = new("Two waves add up")
x = np.linspace(0, 2, 400)
y1 = np.sin(2 * np.pi * x)
ax.plot(x, 3 + y1, color=CYAN, lw=1.2)
ax.plot(x, 3 + y1 + y1, color=YELLOW, lw=2.2)
ax.text(0, 5.3, "in step: 2A", color=YELLOW, fontsize=9)
ax.plot(x, y1, color=CYAN, lw=1.2)
ax.plot(x, -y1, color=PINK, lw=1.2)
ax.plot(x, 0 * x, color=YELLOW, lw=2.2)
ax.text(0, 1.3, "half a wave apart: 0", color=YELLOW, fontsize=9)
ax.set_yticks([])
ax.set_xlabel("x / λ")
save(fig, "t4_interference", r"$\Delta r = m\lambda$ : bigger",
     r"$\Delta r = (m+\frac{1}{2})\lambda$ : cancel")

fig, ax = new("Grid stability")
n = np.arange(0, 40)
ax.plot(n, np.exp(-((n - 20) ** 2) / 20), "o-", ms=3, color=GREEN, label="C ≤ 1: stable")
ax.plot(n, 0.5 * np.cos(np.pi * n) * 1.12 ** n / 30 + 0.0, "o-", ms=3, color=RED,
        label="C > 1: blows up")
ax.set_xlabel("grid point i")
ax.legend(fontsize=8, loc="upper left")
save(fig, "t4_grid", r"$C = v\,\Delta t/\Delta x \leq 1$")

# ======================= Week 6: electrostatics ======================
fig, ax = new("Field lines", axis=False)
box_axes(ax, (-3, 3), (-3, 3))
Y, X = np.mgrid[-3:3:120j, -3:3:120j]
Ex = (X + 1) / ((X + 1) ** 2 + Y ** 2) ** 1.5 - (X - 1) / ((X - 1) ** 2 + Y ** 2) ** 1.5
Ey = Y / ((X + 1) ** 2 + Y ** 2) ** 1.5 - Y / ((X - 1) ** 2 + Y ** 2) ** 1.5
ax.streamplot(X, Y, Ex, Ey, color=CYAN, density=0.9, linewidth=0.8, arrowsize=0.8)
ax.add_patch(Circle((-1, 0), 0.25, color=RED, zorder=3))
ax.add_patch(Circle((1, 0), 0.25, color=BLUE, zorder=3))
ax.text(-1, 0, "+", color=TXT, ha="center", va="center", zorder=4, weight="bold")
ax.text(1, 0, "−", color=TXT, ha="center", va="center", zorder=4, weight="bold")
save(fig, "t5_field", r"$E = \frac{Q}{4\pi\varepsilon_0 r^2}$")

fig, ax = new("Potential and field")
x = np.linspace(-1, 3, 200)
ax.plot(x, 12 - 3 * x + 2 * x ** 2, color=CYAN, lw=2.2, label="V(x) = 12 − 3x + 2x²")
ax.plot(x, 3 - 4 * x, color=PINK, lw=2.2, label="Eₓ = 3 − 4x")
ax.axhline(0, color=MUTED, lw=0.8)
ax.set_xlabel("x, m")
ax.legend(fontsize=8)
save(fig, "t5_potential", r"$E_x = -\frac{dV}{dx}$", r"$V = \frac{Q}{4\pi\varepsilon_0 r}$")

fig, ax = new("Parallel-plate capacitor", axis=False)
box_axes(ax, (0, 10), (0, 10))
ax.add_patch(Rectangle((1, 7.5), 8, 0.4, color=RED))
ax.add_patch(Rectangle((1, 2.1), 8, 0.4, color=BLUE))
for xx in np.arange(1.8, 9, 1.2):
    arrow(ax, xx, 7.3, xx, 2.7, CYAN, lw=1.4)
    ax.text(xx, 8.3, "+", color=RED, ha="center", weight="bold")
    ax.text(xx, 1.3, "−", color=BLUE, ha="center", weight="bold")
ax.text(9.3, 5, "d", color=YELLOW, fontsize=13)
save(fig, "t5_capacitor", r"$C = \frac{\varepsilon_0 A}{d}$", r"$U = \frac{1}{2}CV^2$")

fig, ax = new("Laplace in a box")
n = 41
V = np.zeros((n, n))
V[-1, :] = 100
for _ in range(3000):
    V[1:-1, 1:-1] = 0.25 * (V[:-2, 1:-1] + V[2:, 1:-1] + V[1:-1, :-2] + V[1:-1, 2:])
im = ax.imshow(V, origin="lower", cmap="plasma", extent=(0, 1, 0, 1))
ax.contour(np.linspace(0, 1, n), np.linspace(0, 1, n), V, levels=[10, 25, 50, 75],
           colors=TXT, linewidths=0.7)
ax.set_xlabel("top 100 V, other sides 0 V", fontsize=9)
save(fig, "t5_laplace", r"$\nabla^2 V = -\rho/\varepsilon_0$", r"$\nabla^2 V = 0$ (no charge)")

fig, ax = new("Average of neighbours", axis=False)
box_axes(ax, (0, 10), (0, 10))
for i in range(4):
    for j in range(4):
        edge = i in (0, 3) or j in (0, 3)
        val = "100" if j == 3 and 0 < i < 3 else ("0" if edge else "")
        ax.add_patch(Rectangle((1 + 2 * i, 1 + 2 * j), 2, 2, fill=False, ec=MUTED))
        if val:
            ax.text(2 + 2 * i, 2 + 2 * j, val, color=MUTED, ha="center", va="center")
for (i, j, lab, v) in ((1, 2, "a", "37.5"), (2, 2, "b", "37.5"), (1, 1, "c", "12.5"),
                       (2, 1, "d", "12.5")):
    ax.add_patch(Rectangle((1 + 2 * i, 1 + 2 * j), 2, 2, color="#2A3A6A"))
    ax.text(2 + 2 * i, 2.3 + 2 * j, lab, color=CYAN, ha="center", fontsize=12)
    ax.text(2 + 2 * i, 1.6 + 2 * j, v, color=YELLOW, ha="center", fontsize=10)
save(fig, "t5_grid", r"$V_{i,j} = \frac{1}{4}(V_{\leftarrow}+V_{\rightarrow}+V_{\uparrow}+V_{\downarrow})$")

# ======================= Week 7: DC circuits =========================
def resistor(ax, x0, y0, x1, y1, color=TXT):
    """Zig-zag resistor between two points (horizontal or vertical)."""
    n = 6
    xs = np.linspace(x0, x1, 2 * n + 1)
    ys = np.linspace(y0, y1, 2 * n + 1)
    off = np.array([0] + [(-1) ** k * 0.3 for k in range(2 * n - 1)] + [0])
    if y0 == y1:
        ax.plot(xs, ys + off, color=color, lw=1.8)
    else:
        ax.plot(xs + off, ys, color=color, lw=1.8)


fig, ax = new("Series and parallel", axis=False)
box_axes(ax, (0, 10), (0, 10))
ax.plot([0.5, 2], [8, 8], color=TXT)
resistor(ax, 2, 8, 4.5, 8, CYAN)
resistor(ax, 5, 8, 7.5, 8, PINK)
ax.plot([4.5, 5], [8, 8], color=TXT)
ax.plot([7.5, 9.5], [8, 8], color=TXT)
ax.text(5, 9, "series: same I", color=TXT, ha="center")
ax.plot([0.5, 2, 2], [3, 3, 4.2], color=TXT)
ax.plot([2, 2], [3, 1.8], color=TXT)
ax.plot([2, 3.5], [4.2, 4.2], color=TXT)
ax.plot([2, 3.5], [1.8, 1.8], color=TXT)
resistor(ax, 3.5, 4.2, 6.5, 4.2, CYAN)
resistor(ax, 3.5, 1.8, 6.5, 1.8, PINK)
ax.plot([6.5, 8, 8], [4.2, 4.2, 1.8], color=TXT)
ax.plot([6.5, 8], [1.8, 1.8], color=TXT)
ax.plot([8, 9.5], [3, 3], color=TXT)
ax.text(5, 5.4, "parallel: same V", color=TXT, ha="center")
save(fig, "t6_resistors", r"$R_{eq} = R_1 + R_2$", r"$\frac{1}{R_{eq}} = \frac{1}{R_1}+\frac{1}{R_2}$")

fig, ax = new("One loop (KVL)", axis=False)
box_axes(ax, (0, 10), (0, 10))
ax.plot([2, 2], [2, 4], color=TXT)
ax.plot([1.3, 2.7], [4, 4], color=YELLOW, lw=3)
ax.plot([1.7, 2.3], [4.6, 4.6], color=YELLOW, lw=3)
ax.plot([2, 2, 3], [4.6, 8, 8], color=TXT)
resistor(ax, 3, 8, 7, 8, CYAN)
ax.plot([7, 8, 8], [8, 8, 6.5], color=TXT)
resistor(ax, 8, 6.5, 8, 3, PINK)
ax.plot([8, 8, 2], [3, 2, 2], color=TXT)
ax.text(0.2, 4.2, "12 V", color=YELLOW)
ax.text(5, 8.8, "2 Ω", color=CYAN, ha="center")
ax.text(8.6, 4.7, "4 Ω", color=PINK)
ax.text(5, 5, "I = 2 A\n↻", color=GREEN, ha="center", fontsize=12)
save(fig, "t6_kvl", r"$12 - 2I - 4I = 0$", r"$\sum I_{in} = \sum I_{out}$")

fig, ax = new("Charging a capacitor")
t = np.linspace(0, 6, 300)
ax.plot(t, 1 - np.exp(-t), color=CYAN, lw=2.4, label="V_C / Vₛ")
ax.plot(t, np.exp(-t), color=PINK, lw=1.8, ls="--", label="I / I₀")
for k in (1, 5):
    v = 1 - np.exp(-k)
    ax.plot([k], [v], "o", color=YELLOW)
    ax.text(k + 0.15, v - 0.1, f"{100 * v:.0f}%", color=YELLOW)
ax.set_xlabel("t / τ")
ax.legend(fontsize=8, loc="center right")
save(fig, "t6_rc", r"$V_C = V_s(1 - e^{-t/RC})$", r"$\tau = RC$")

fig, ax = new("Reaching a threshold")
t = np.linspace(0, 100, 300)
tau = 20
ax.plot(t, 3.3 * (1 - np.exp(-t / tau)), color=CYAN, lw=2.4)
ax.axhline(2.0, color=PINK, ls="--", lw=1.5)
tth = -tau * np.log(1 - 2 / 3.3)
ax.plot([tth, tth], [0, 2], color=YELLOW, ls=":")
ax.text(tth + 2, 0.4, f"{tth:.1f} ms", color=YELLOW)
ax.text(60, 2.1, "V_th = 2 V", color=PINK, fontsize=9)
ax.set_xlabel("t, ms  (R = 2 kΩ, C = 10 μF)")
ax.set_ylabel("V, V")
save(fig, "t6_threshold", r"$t_{th} = -RC\,\ln(1 - V_{th}/V_s)$", r"$t_{50} \approx 0.69\,RC$")

# ======================= Week 8: magnetism ===========================
fig, ax = new("Charge in a magnetic field", axis=False)
box_axes(ax, (0, 10), (0, 10))
for xx in np.arange(1, 10, 1.5):
    for yy in np.arange(1, 10, 1.5):
        ax.plot(xx, yy, ".", color=MUTED, ms=5)
ax.add_patch(Circle((5, 5.3), 3, fill=False, ec=CYAN, lw=2))
ax.add_patch(Circle((8, 5.3), 0.3, color=RED, zorder=3))
arrow(ax, 8, 5.3, 8, 8, GREEN, "v", 0.4, 0)
arrow(ax, 8, 5.3, 6.2, 5.3, PINK, "F", 0, 0.5)
ax.text(0.3, 0.2, "B out of the page (•)", color=MUTED, fontsize=9)
save(fig, "t7_lorentz", r"$\vec F = q(\vec E + \vec v\times\vec B)$", r"$r = \frac{mv}{|q|B}$")

fig, ax = new("Field of a long wire")
r = np.linspace(1, 20, 200)
ax.plot(r, 4e-7 * np.pi * 2.0 / (2 * np.pi * r * 1e-3) * 1e6, color=CYAN, lw=2.4)
ax.plot([5], [80], "o", color=YELLOW)
ax.text(5.8, 80, "5 mm → 80 μT", color=YELLOW)
ax.set_xlabel("r, mm   (I = 2 A)")
ax.set_ylabel("B, μT")
save(fig, "t7_wire", r"$B = \frac{\mu_0 I}{2\pi r}$", r"$B = \mu_0 n I$ (solenoid)")

fig, ax = new("Faraday's law")
t = np.linspace(0, 40, 400)
B = np.clip(0.1 + 0.2 * (t - 10) / 20, 0.1, 0.3)
emf = np.where((t > 10) & (t < 30), 0.8, 0)
ax.plot(t, B, color=CYAN, lw=2.2, label="B, T")
ax.plot(t, emf, color=PINK, lw=2.2, label="|emf|, V")
ax.set_xlabel("t, ms")
ax.legend(fontsize=8, loc="center right")
ax.text(4, 0.9, "emf only while B changes", color=YELLOW, fontsize=9)
ax.set_ylim(0, 1.0)
save(fig, "t7_faraday", r"$\mathcal{E} = -N\frac{d\Phi}{dt}$", r"$\Phi = BA\cos\theta$")

fig, ax = new("RL circuit")
t = np.linspace(0, 600, 300)
ax.plot(t, 50 * (1 - np.exp(-t / 100)), color=CYAN, lw=2.4, label="L = 10 mH")
ax.plot(t, 50 * (1 - np.exp(-t / 200)), color=PINK, lw=2, ls="--", label="L = 20 mH")
ax.set_xlabel("t, μs  (5 V, 100 Ω)")
ax.set_ylabel("i, mA")
ax.legend(fontsize=8, loc="lower right")
save(fig, "t7_rl", r"$i(t) = \frac{V}{R}(1 - e^{-t/\tau})$", r"$\tau = L/R,\;\;U=\frac{1}{2}LI^2$")


def transformer(name, title, formulas):
    fig, ax = new(title, axis=False)
    box_axes(ax, (0, 10), (0, 10))
    ax.add_patch(Rectangle((3, 1.5), 4, 7, fill=False, ec=MUTED, lw=6))
    for k in range(5):
        ax.add_patch(Circle((3, 2.8 + k * 1.1), 0.5, fill=False, ec=CYAN, lw=2))
    for k in range(2):
        ax.add_patch(Circle((7, 4.2 + k * 1.1), 0.5, fill=False, ec=PINK, lw=2))
    ax.text(1.3, 9, r"$N_1$", color=CYAN, fontsize=14)
    ax.text(7.9, 9, r"$N_2$", color=PINK, fontsize=14)
    ax.text(0.5, 0.3, "10 V, N₁ = 100   →   2 V, N₂ = 20", color=TXT, fontsize=9)
    save(fig, name, *formulas)


transformer("t7_transformer", "Transformer", [r"$\frac{V_2}{V_1} = \frac{N_2}{N_1}$",
                                                r"$|M| = k\sqrt{L_1L_2}$"])

# ======================= Week 9: AC circuits =========================
fig, ax = new("Impedance triangle", axis=False)
box_axes(ax, (0, 10), (0, 10))
ax.add_patch(Polygon([[1, 2], [8, 2], [8, 7.5]], fill=False, ec=TXT, lw=1))
arrow(ax, 1, 2, 8, 2, CYAN, r"$R$", -3.5, -0.7)
arrow(ax, 8, 2, 8, 7.5, PINK, r"$X_L - X_C$", 0.6, -2.5)
arrow(ax, 1, 2, 8, 7.5, YELLOW, r"$Z$", -4.2, -1.6)
ax.text(2.3, 2.4, r"$\Delta\varphi$", color=TXT, fontsize=13)
save(fig, "t15_impedance", r"$Z = \sqrt{R^2 + (X_L - X_C)^2}$",
     r"$X_L = \omega L,\;\;X_C = \frac{1}{\omega C}$")

fig, ax = new("Power in AC")
t = np.linspace(0, 2, 400)
dp = np.pi / 4
v = np.cos(2 * np.pi * t)
i = np.cos(2 * np.pi * t + dp)
ax.plot(t, v, color=CYAN, lw=1.5, label="v(t)")
ax.plot(t, i, color=PINK, lw=1.5, label="i(t)")
ax.plot(t, v * i, color=YELLOW, lw=2.2, label="p = iv")
ax.axhline(0.5 * np.cos(dp), color=GREEN, ls="--", lw=1.5, label="average")
ax.set_xlabel("t / T")
ax.set_ylim(-1.3, 1.9)
ax.legend(fontsize=8, ncol=2, loc="upper center")
save(fig, "t15_power", r"$P_{avg} = \frac{1}{2}I_mV_m\cos\Delta\varphi$")

fig, ax = new("Effective (RMS) value")
t = np.linspace(0, 2, 400)
ax.plot(t, np.cos(2 * np.pi * t), color=CYAN, lw=2.2)
ax.axhline(1, color=PINK, ls=":", lw=1.2)
ax.axhline(1 / np.sqrt(2), color=YELLOW, ls="--", lw=1.8)
ax.text(1.35, 1.05, "Vₘ", color=PINK)
ax.text(1.35, 0.55, "V_eff ≈ 0.71 Vₘ", color=YELLOW, fontsize=9)
ax.set_xlabel("t / T")
ax.set_ylim(-1.2, 1.3)
save(fig, "t15_rms", r"$V_{eff} = \frac{V_m}{\sqrt{2}}$", r"$P = I_{eff}V_{eff}$")

transformer("t15_transformer", "Transformer", [r"$\frac{V_2}{V_1} = \frac{N_2}{N_1}$",
                                                 r"$\eta = P_2/P_1$"])

# ======================= Week 9: problem practice ====================
fig, ax = new("Find A from the range")
t = np.linspace(0, 2, 400)
ax.plot(t, 3 + 5 * np.cos(2 * np.pi * t), color=CYAN, lw=2.2)
ax.axhline(3, color=YELLOW, ls="--", lw=1.4)
ax.axhline(8, color=MUTED, ls=":", lw=1)
ax.axhline(-2, color=MUTED, ls=":", lw=1)
ax.text(1.55, 3.3, "centre 3 cm", color=YELLOW, fontsize=9)
ax.annotate("", (0.5, 3), (0.5, -2), arrowprops=dict(arrowstyle="<->", color=PINK))
ax.text(0.55, 0, "A = 5 cm", color=PINK, fontsize=9)
ax.set_ylabel("x, cm")
ax.set_xlabel("t / T")
save(fig, "t16_amplitude", r"$v_{max} = A\omega,\;\;a_{max} = A\omega^2$",
     r"$T = 2\pi\sqrt{L/g}$")

fig, ax = new("Which way does it go?")
x = np.linspace(0, 2, 400)
ax.plot(x, 0.024 * np.cos(8 * x), color=CYAN, lw=2.2, label="t = 0")
ax.plot(x, 0.024 * np.cos(8 * x - 20 * 0.05), color=PINK, lw=1.6, ls="--", label="t = 0.05 s")
arrow(ax, 0.8, -0.032, 1.3, -0.032, GREEN, "right", 0.25, 0)
ax.set_ylim(-0.038, 0.035)
ax.set_xlabel("x, m")
ax.legend(fontsize=8, loc="upper right")
save(fig, "t16_direction", r"$y = A\cos(kx - \omega t)$ → right",
     r"$\lambda = 2\pi/k,\;\;v = \omega/k$")

fig, ax = new("Beats: 440 Hz + 446 Hz")
t = np.linspace(0, 0.34, 8000)
ax.plot(t, np.cos(2 * np.pi * 440 * t) + np.cos(2 * np.pi * 446 * t), color=CYAN, lw=0.4)
ax.plot(t, 2 * np.abs(np.cos(np.pi * 6 * t)), color=YELLOW, lw=1.8)
ax.set_xlabel("t, s")
save(fig, "t16_beats", r"$f_{beat} = |f_1 - f_2| = 6$ Hz",
     r"closed pipe: $f_n = \frac{nv}{4L}$, n odd")

# ======================= Week 10: Maxwell ============================
fig, ax = new("Maxwell's equations", axis=False)
box_axes(ax, (0, 10), (0, 10))
eqs = [(r"$\oint \vec E\cdot d\vec A = Q_{enc}/\varepsilon_0$", CYAN),
       (r"$\oint \vec B\cdot d\vec A = 0$", PINK),
       (r"$\oint \vec E\cdot d\vec l = -\frac{d\Phi_B}{dt}$", GREEN),
       (r"$\oint \vec B\cdot d\vec l = \mu_0 I + \mu_0\varepsilon_0\frac{d\Phi_E}{dt}$", YELLOW)]
for k, (e, col) in enumerate(eqs):
    ax.text(5, 9 - 2.4 * k, e, color=col, ha="center", va="center", fontsize=12)
fig.savefig(os.path.join(OUT, "t8_maxwell.png"))
plt.close(fig)

fig = plt.figure(figsize=(3.3, 4.1), dpi=100)
fig.text(0.5, 0.95, "Light: E and B together", ha="center", va="top",
         fontsize=12, fontweight="bold")
ax = fig.add_axes([0.02, 0.28, 0.96, 0.62], projection="3d")
ax.set_facecolor(BG)
z = np.linspace(0, 4 * np.pi, 200)
ax.plot(z, np.sin(z), 0 * z, color=CYAN, lw=2, label="E")
ax.plot(z, 0 * z, np.sin(z), color=PINK, lw=2, label="B")
ax.plot(z, 0 * z, 0 * z, color=MUTED, lw=1)
ax.set_axis_off()
ax.legend(fontsize=9, loc="upper left")
ax.view_init(20, -60)
save(fig, "t8_emwave", r"$c = \frac{1}{\sqrt{\mu_0\varepsilon_0}}$", r"$B = E/c$")

fig, ax = new("A transmission line", axis=False)
box_axes(ax, (0, 10), (0, 10))
for k in range(3):
    x0 = 0.5 + 3 * k
    ax.plot([x0, x0 + 0.5], [7, 7], color=TXT)
    for j in range(4):
        ax.add_patch(matplotlib.patches.Arc((x0 + 0.75 + 0.5 * j, 7), 0.5, 0.8,
                                            theta1=0, theta2=180, color=CYAN, lw=1.8))
    ax.plot([x0 + 2.5, x0 + 3], [7, 7], color=TXT)
    ax.plot([x0 + 2.7, x0 + 2.7], [7, 4.4], color=TXT)
    ax.plot([x0 + 2.3, x0 + 3.1], [4.4, 4.4], color=PINK, lw=2.5)
    ax.plot([x0 + 2.3, x0 + 3.1], [3.9, 3.9], color=PINK, lw=2.5)
    ax.plot([x0 + 2.7, x0 + 2.7], [3.9, 2], color=TXT)
ax.plot([0.5, 9.5], [2, 2], color=TXT)
ax.text(1.4, 8, "L'Δx", color=CYAN)
ax.text(3.6, 5, "C'Δx", color=PINK)
save(fig, "t8_line", r"$u = \frac{1}{\sqrt{L'C'}}$", r"$Z_0 = \sqrt{L'/C'}$")

fig, ax = new("Echo from the load")
x = np.linspace(0, 10, 400)
p = lambda c: np.exp(-((x - c) ** 2) / 0.3)
for off, G, lab, col in ((4, 1, "open: Γ = +1", GREEN), (2, 0, "matched: Γ = 0", YELLOW),
                         (0, -1, "short: Γ = −1", PINK)):
    ax.plot(x, off + p(5), color=CYAN, lw=1.5)
    ax.plot(x, off + G * p(8.5), color=col, lw=2)
    ax.text(0.1, off + 0.55, lab, color=col, fontsize=9)
ax.set_yticks([])
ax.set_xticks([])
ax.set_xlabel("incoming (blue) → reflected")
save(fig, "t8_reflect", r"$\Gamma = \frac{Z_L - Z_0}{Z_L + Z_0}$")

fig, ax = new("TDR: find the fault")
t = np.linspace(0, 20, 600)
ax.plot(t, np.exp(-((t - 1) ** 2) / 0.2) + 0.6 * np.exp(-((t - 13) ** 2) / 0.2),
        color=CYAN, lw=2)
ax.annotate("", (1, 1.15), (13, 1.15), arrowprops=dict(arrowstyle="<->", color=YELLOW))
ax.text(7, 1.22, "12 ns", color=YELLOW, ha="center")
ax.text(13.3, 0.6, "echo", color=PINK)
ax.set_ylim(0, 1.45)
ax.set_xlabel("t, ns")
save(fig, "t8_tdr", r"$d = \frac{u\,\Delta t}{2} = 1.80$ m", r"$S = u\,\Delta t/\Delta x \leq 1$")

# ======================= Week 11: materials ==========================
fig, ax = new("Wire resistance")
A = np.linspace(0.25, 2, 200)
ax.plot(A, 1.7e-8 * 0.1 / (A * 1e-6) * 1000, color=CYAN, lw=2.4)
ax.plot([1, 0.5], [1.7, 3.4], "o", color=YELLOW)
ax.text(1.05, 1.9, "1 mm²: 1.7 mΩ", color=YELLOW, fontsize=9)
ax.text(0.55, 3.6, "half area: 2×", color=YELLOW, fontsize=9)
ax.set_xlabel("A, mm²  (copper, L = 10 cm)")
ax.set_ylabel("R, mΩ")
save(fig, "t9_wire", r"$R = \frac{\rho L}{A}$", r"$P = I^2R$")

fig, ax = new("Dielectric in a capacitor", axis=False)
box_axes(ax, (0, 10), (0, 10))
ax.add_patch(Rectangle((1, 8), 8, 0.4, color=RED))
ax.add_patch(Rectangle((1, 1.6), 8, 0.4, color=BLUE))
ax.add_patch(Rectangle((1, 2.3), 8, 5.4, color="#2A3A6A"))
for xx in np.arange(2, 9, 1.6):
    for yy in (3.3, 5.0, 6.7):
        ax.add_patch(matplotlib.patches.Ellipse((xx, yy), 0.8, 1.2, color=PURPLE, alpha=0.8))
        ax.text(xx, yy + 0.25, "−", color=BG, ha="center", va="center", fontsize=9, weight="bold")
        ax.text(xx, yy - 0.3, "+", color=BG, ha="center", va="center", fontsize=9, weight="bold")
ax.text(5, 0.6, "charges shift: polarization", color=MUTED, ha="center", fontsize=9)
save(fig, "t9_dielectric", r"$C = \varepsilon_r C_{vacuum}$", r"$E = E_{vacuum}/\varepsilon_r$")

fig, ax = new("Hysteresis of iron")
h = np.linspace(-3, 3, 300)
ax.plot(h, np.tanh(h + 1), color=CYAN, lw=2.2)
ax.plot(h, np.tanh(h - 1), color=PINK, lw=2.2)
ax.axhline(0, color=MUTED, lw=0.8)
ax.axvline(0, color=MUTED, lw=0.8)
ax.plot([0], [np.tanh(1)], "o", color=YELLOW)
ax.text(-2.9, 0.75, "stays magnetized\nat H = 0", color=YELLOW, fontsize=9)
ax.set_xlabel("H")
ax.set_ylabel("B")
save(fig, "t9_hysteresis", r"$B = \mu H$ (simple model)")

fig, ax = new("Energy bands", axis=False)
box_axes(ax, (0, 10), (0, 10))
ax.add_patch(Rectangle((1, 6.5), 8, 2, color=CYAN, alpha=0.35))
ax.add_patch(Rectangle((1, 1.5), 8, 2, color=PINK, alpha=0.35))
ax.text(6.5, 7.9, "conduction band", ha="center", color=TXT)
ax.text(6.5, 1.9, "valence band", ha="center", color=TXT)
ax.annotate("", (8, 6.5), (8, 3.5), arrowprops=dict(arrowstyle="<->", color=YELLOW))
ax.text(8.2, 5, "gap", color=YELLOW)
ax.add_patch(Circle((3.5, 7.0), 0.3, color=BLUE))
ax.add_patch(Circle((3.5, 3.0), 0.3, fill=False, ec=TXT, lw=1.5))
arrow(ax, 3.5, 3.4, 3.5, 6.6, GREEN, lw=1.5)
ax.text(4.0, 7.0, "electron", color=TXT, fontsize=9, va="center")
ax.text(4.0, 3.0, "hole (+)", color=TXT, fontsize=9, va="center")
save(fig, "t9_bands", r"n-type: extra $e^-$", r"p-type: extra holes")

fig, ax = new("Diode: one-way current")
v = np.linspace(-1, 0.8, 300)
ax.plot(v, np.clip(1e-6 * (np.exp(v / 0.04) - 1), -1, 12), color=CYAN, lw=2.4)
ax.axhline(0, color=MUTED, lw=0.8)
ax.axvline(0, color=MUTED, lw=0.8)
ax.text(-0.95, 1.5, "reverse:\nalmost no current", color=PINK, fontsize=9)
ax.text(0.0, 9, "forward:\ncurrent flows", color=GREEN, fontsize=9)
ax.set_xlabel("V (shape only)")
ax.set_ylabel("I")
ax.set_xticks([])
ax.set_yticks([])
save(fig, "t9_diode", r"$\sigma = q(n\mu_n + p\mu_p)$", r"$\rho = 1/\sigma$")

print("figures written to", os.path.abspath(OUT))
