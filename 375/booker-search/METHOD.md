# Mathematics and exact search coverage

This implementation searches for integer solutions of

$$
x^3+y^3+Z^3=375,\qquad \gcd(x,y,Z)=1.
$$

It uses Booker's fixed-target gap method, with selected Booker–Sutherland refinements and special handling of the cube factor in $375=3\cdot5^3$. The native worker and Python reference have different, explicitly defined search regions. This is an implementation of that approach; it does not reproduce every optimization in the authors' production software or establish a performance ranking against other implementations.

## 1. The gap identity

Put $s=x+y$, $D=|s|$, and $t=x-y$. Then

$$
4(375-Z^3)=s^3+3st^2,
\qquad
\Delta=t^2=\frac{4(375-Z^3)-s^3}{3s}.
$$

Thus $Z^3\equiv375\pmod D$. For each modular cube root, the search enumerates the corresponding arithmetic progression and tests whether $\Delta$ is a nonnegative integer square. Reconstruction is

$$
x=(s+t)/2,\qquad y=(s-t)/2,
$$

with $t\ge0$ and $t\equiv s\pmod2$. Every emitted triple is checked in the original equation with exact integers. The case $D=0$ is impossible for this target, because it would require $Z^3=375$.

Since $375\equiv-3\pmod9$, all three cubes must be $-1\pmod9$, and

$$
x\equiv y\equiv Z\equiv-1\pmod3.
$$

Consequently $s\equiv1\pmod3$, and $3\mid D$ is impossible. These reductions follow the gap-search framework in [Booker, §2](https://arxiv.org/abs/1903.04284).

## 2. What the native worker covers

For supplied bounds $A=\mathtt{d\_start}$, $B=\mathtt{d\_stop}$, and $R=\mathtt{ratio\_max}$, its exact region is

$$
\begin{gathered}
A\le D<B,\qquad D=|x+y|,\qquad x\ge y,\qquad (x+y)Z<0,\\
\left\lfloor\frac{3847D}{1000}\right\rfloor
\le |Z|\le RD.
\end{gathered}
$$

A nonzero `z_max` adds the inclusive restriction $|Z|\le\mathtt{z\_max}$. Therefore the actual upper bound is the minimum of that cap and $RD$; zero means no additional cap. The gap interval is half-open, while both coordinate bounds are inclusive.

The worker imposes **no ordering of absolute coordinate values**. It includes equal-coordinate solutions when they satisfy this region. The standard argument with $|x|>|y|>|Z|>\sqrt{375}$ motivates the lower bound: $\alpha=\sqrt[3]2-1$ gives $D<\alpha|Z|$, and $3847/1000<\alpha^{-1}$. The implementation uses the stated rational floor exactly, without a floating-point boundary decision. This region is not a complete coordinate-height box, and the finite upper ratio excludes solutions with $|Z|/D>R$.

Internally $z=|Z|>0$ and $K=\operatorname{sgn}(Z)375$. The sign of $Z$ is fixed by $D\bmod3$: $K=375$ for $D\equiv2$, and $K=-375$ for $D\equiv1$. Negating all coordinates when necessary gives the normalized equation with target $K$, distinguished coordinate $z$, and pair sum $-D$. Its discriminant is

$$
\Delta=\frac{4(z^3-K)-D^3}{3D}.
$$

The worker finds every root of $z^3\equiv K\pmod D$, then applies necessary congruences and exact square testing. A completed run establishes coverage only of its declared region. A validated partial terminal record establishes only the completed gap prefix. Receiving a hit alone does not complete that gap.

## 3. Why the modulo-81 filter is valid for 375

The published [Booker–Sutherland paper, §3, Lemma 3.2](https://arxiv.org/pdf/2007.01209), states its development for cube-free targets. The following specialization uses the reciprocity calculation in its proof, which itself does not require cube-freeness. It is not an assertion that the paper's entire cube-free algorithm applies unchanged to 375.

Write $\zeta=\exp(2\pi i/3)$. That calculation gives, for a solution at target 375,

$$
\chi(x,y)=\zeta^{-(y-x)/3}
\left(\frac{\zeta x+\zeta^{-1}y}{125}\right)_3
\in\{0,1\},
$$

where the parentheses denote the cubic residue symbol in $\mathbb Z[\zeta]$. The exponent is integral by the modulo-3 restriction above.

The prime 5 is inert in this ring: $T^2+T+1$ has no root over $\mathbb F_5$. Moreover

$$
\zeta x+\zeta^{-1}y=-y+(x-y)\zeta
$$

is divisible by 5 exactly when both $x$ and $y$ are. In a primitive solution this cannot happen, since the equation would then force $5\mid Z$ as well. The symbol is therefore nonzero. Its denominator is $5^3$, so multiplicativity makes it the cube of a cube root of unity, hence 1. It follows that $\zeta^{-(y-x)/3}=1$, and symmetry gives

$$
\boxed{x\equiv y\equiv Z\pmod9.}
$$

This also holds for imprimitive solutions at 375. Their common divisor is exactly 5, since its cube divides 375. Dividing the coordinates by 5 gives an integer solution at target 3, to which Cassels' congruence applies; multiplying back preserves equality modulo 9. Cassels' result and its reciprocity explanation are discussed in §3 of the same paper.

Now use the exact identity

$$
4\cdot375-3s^2Z
=3s(x-y)^2+(s-2Z)^2(s+Z).
$$

The right side is divisible by 243: both differences are divisible by 9, and $s+Z$ is divisible by 3. Therefore

$$
D^2Z\equiv500\equiv14\pmod{81},
\qquad
\boxed{Z\equiv14D^{-2}\pmod{81}.}
$$

The inverse exists because $3\nmid D$. In native normalized variables this becomes

$$
z\equiv(4K/3)D^{-2}\pmod{81}.
$$

It supplies one residue class per gap, combined with the cube roots modulo $D$ by CRT. The specialization is enabled only for targets $\pm375$. It is a proved necessary condition, not an empirical residue preference.

## 4. Primitive restrictions and singular roots at 5

For a solution at 375 the common divisor is either 1 or 5. Thus primitiveness is equivalent to the coordinates not all being divisible by 5; the implementation also checks the full gcd before emitting a primitive hit.

If $5\mid D$, then the cubic congruence forces $5\mid Z$. In a primitive solution $x,y$ are units modulo 5, with $y\equiv-x$, so

$$
x^2-xy+y^2\equiv3x^2\not\equiv0\pmod5.
$$

Using $375-Z^3=(x+y)(x^2-xy+y^2)$ gives

$$
v_5(D)=v_5(375-Z^3)\ge3.
$$

Therefore primitive mode discards gaps with $v_5(D)=1$ or 2, but **retains $125\mid D$**. In normalized variables, for $a=v_5(D)\ge3$, it also requires

$$
v_5(z^3-K)=a.
$$

The cube-root condition already ensures valuation at least $a$; the additional test rejects roots with $z^3\equiv K\pmod{5^{a+1}}$. This test is constant along each root progression modulo $D$: since $5\mid z$, replacing $z$ by $z+jD$ changes its cube by a multiple of $5^{a+2}$. Rejecting the entire progression is therefore exact.

The full singular root lists are necessary. For $z^3\equiv K\pmod{5^a}$, with $K=\pm375$:

| Exponent | Complete root description | Number |
|---|---|---:|
| $a=1$ | $5\mid z$ modulo 5 | 1 |
| $a=2$ | $5\mid z$ modulo 25 | 5 |
| $a=3$ | $5\mid z$ modulo 125 | 25 |
| $a\ge4$ | $z=5w$, $w^3\equiv K/125\pmod{5^{a-3}}$ | 25 |

In the last row cubing is invertible on the units modulo a power of 5. There is one unit root modulo $5^{a-3}$, with 25 lifts for $w$ modulo $5^{a-1}$. The imprimitive diagnostic mode retains the valuation-1 and valuation-2 gaps and disables the primitive valuation test.

## 5. Exact sieves and adaptive CRT

For every auxiliary odd prime $p\nmid3D$, the discriminant has the form

$$
\Delta\equiv A_pz^3+B_p\pmod p,
\quad
A_p=4(3D)^{-1},\quad
B_p=-(4K+D^3)(3D)^{-1}.
$$

The allowed set contains every residue making this expression a quadratic residue, including zero. Primes dividing $D$ are skipped here because the inverse does not exist. The worker also imposes the necessary modulo-27 discriminant condition and, for odd $D$, $\Delta\equiv1\pmod8$. Remaining square and parity decisions use GMP, followed by equation and gcd verification.

For long progressions, one auxiliary prime is incorporated into CRT enumeration. Its actual allowed set $S_D(p)$ is computed from the exact residue mask; the surviving fraction is $|S_D(p)|/p$. Selection uses the score $\log|S_D(p)|/\log p$, with length thresholds that avoid setup on short progressions. This follows the selection principle in [Booker–Sutherland, Algorithm 3.5](https://arxiv.org/pdf/2007.01209), but this implementation uses at most one such prime and applies the others as residue masks.

Every allowed lifted progression is enumerated. Floating-point logarithms affect only which valid prime is selected, not the arithmetic acceptance conditions or coverage. Switching this optimization off changes work performed, not the set of solutions in the region.

## 6. Independent reference and finite verification

`reference_booker.py` searches the complete rectangle

$$
D_{\min}\le|x+y|\le D_{\max},\qquad Z_{\min}\le Z\le Z_{\max},\qquad x\ge y.
$$

Its API bounds are inclusive. The CLI translates its half-open gap interval into these bounds. The reference has no ratio, opposite-sign, large-coordinate, or unequal-coordinate restriction, and does not use the native modulo-81 or adaptive CRT filters. It covers small and equal-coordinate exceptions inside its rectangle. Different distinguished coordinates can produce permutations of the same solution; output retains the coordinates belonging to the actual search witness.

For $|Z|\le H$, put $M=375+H^3$. The gap identity implies

$$
D^3\le4M,\qquad
|x|,|y|\le\frac{D_{\max}+\sqrt{4M/(3D_{\min})}}2.
$$

The second bound makes an independent finite coordinate-enumeration oracle exhaustive for a reference rectangle. The first gives a sufficient gap limit $D_{\max}=\lfloor\sqrt[3]{4M}\rfloor$ to cover every solution with the chosen distinguished coordinate bounded by $H$. To check a coordinate box $\max(|x|,|y|,|Z|)\le H$, the simpler conservative choice $D_{\max}=2H$, followed by that coordinate-height filter, also suffices.

Tests compare native and reference regions, enumerate modular roots directly, check the specialized congruences against independently constructed residue witnesses, and exercise nonempty positive controls. In particular, $(5,5,5)$ tests the reference's small equal-coordinate case; $(20,-25,20)$ tests a native boundary case. Empty primitive-375 output alone is not treated as validation of a filter, and a finite unsuccessful search is not a nonexistence proof.
