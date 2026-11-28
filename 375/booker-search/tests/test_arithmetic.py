"""Independent finite checks of the arithmetic used by the 375 specialization.

These checks enumerate residue rings directly.  They do not use the native
root solver, reciprocity lookup, or square-sieve implementation to construct
their expected answers.
"""
from __future__ import annotations

from math import gcd
from pathlib import Path
import sys
import unittest

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT))

from reference_booker import cube_roots_mod, cube_roots_prime_power, search


def valuation(value: int, prime: int) -> int:
    """The tests only ask for valuations of nonzero integers."""
    if value == 0:
        raise ValueError("valuation of zero is not finite")
    result = 0
    while value % prime == 0:
        value //= prime
        result += 1
    return result


class ArithmeticSpecialization(unittest.TestCase):
    def test_reference_includes_small_and_equal_coordinate_375_controls(self):
        actual = {tuple(sorted(xyz)) for xyz in search(375, 1, 40, -25, 25)}
        self.assertEqual(actual, {(5, 5, 5), (-25, 20, 20)})
        self.assertEqual(list(search(375, 1, 40, -25, 25, primitive_only=True)), [])

    def test_singular_five_power_roots_match_every_residue(self):
        for target in (375, -375):
            for exponent in (1, 2, 3, 4, 5):
                modulus = 5 ** exponent
                expected = tuple(r for r in range(modulus)
                                 if (r ** 3 - target) % modulus == 0)
                with self.subTest(target=target, exponent=exponent):
                    self.assertEqual(cube_roots_prime_power(target, 5, exponent), expected)
                    self.assertEqual(cube_roots_mod(target, modulus), expected)
                    if exponent >= 3:
                        self.assertEqual(len(expected), 25)

    def test_cubic_reciprocity_condition_gives_one_class_modulo_81(self):
        # Native convention: z > 0, x+y = -d, and the equation has target K.
        # x == y == z (mod 9) gives 9 | x-y.  The exact cubic identity then
        # gives 4*z^3-d^3 == 4*K (mod 243).  Directly enumerate the residues.
        for target in (375, -375):
            epsilon = 1 if target % 9 == 3 else 2
            for gap in range(1, 244):
                if gap % 3 == 0:
                    continue
                signed_target = target if gap % 3 == epsilon else -target
                roots = [z for z in range(243)
                         if (4 * z ** 3 - gap ** 3 - 4 * signed_target) % 243 == 0]
                with self.subTest(target=target, gap=gap):
                    self.assertEqual(len(roots), 3)
                    self.assertEqual(len({z % 81 for z in roots}), 1)
                    self.assertTrue(all(z % 9 == 4 * gap % 9 for z in roots))

    def test_modulo_81_filter_keeps_all_locally_compatible_coordinates(self):
        # This deliberately constructs x,y independently of the d,z reduction.
        # Each root z is then looked up by its cube in Z/243Z.
        cube_roots: dict[int, list[int]] = {}
        for z in range(243):
            cube_roots.setdefault(z ** 3 % 243, []).append(z)
        checked = 0
        for target in (375, -375):
            epsilon = 1 if target % 9 == 3 else 2
            for x in range(epsilon, 243, 3):
                for y in range(x % 9, 243, 9):
                    for z in cube_roots.get((target - x ** 3 - y ** 3) % 243, []):
                        if z % 9 != x % 9:
                            continue
                        pair_sum = x + y
                        self.assertEqual((4 * z ** 3 + pair_sum ** 3 - 4 * target) % 243, 0)
                        checked += 1
        self.assertGreater(checked, 1_000)

    def test_five_adic_filter_preserves_every_primitive_local_witness(self):
        # A local witness has x a unit, y=-d-x and 5|z.  Reducing the equation
        # modulo 5*d suffices to independently distinguish v5(z^3-K)=v5(d)
        # from the imprimitive branch.  No native candidate generation is used.
        for target in (375, -375):
            for exponent in range(1, 6):
                gap = 5 ** exponent
                modulus = 5 * gap
                primitive_witnesses = 0
                rejected_roots = 0
                for z in range(0, modulus, 5):
                    if (z ** 3 - target) % gap:
                        continue
                    exact_valuation = valuation(z ** 3 - target, 5)
                    keep = exact_valuation == exponent
                    rejected_roots += not keep
                    for x in range(5):
                        y = -gap - x
                        if (x ** 3 + y ** 3 + z ** 3 - target) % modulus:
                            continue
                        is_primitive_locally = gcd(gcd(x, y), 5) == 1
                        self.assertEqual(keep, is_primitive_locally)
                        primitive_witnesses += is_primitive_locally
                with self.subTest(target=target, exponent=exponent):
                    if exponent < 3:
                        self.assertEqual(primitive_witnesses, 0)
                    else:
                        self.assertGreater(primitive_witnesses, 0)
                        self.assertGreater(rejected_roots, 0)

    def test_exact_five_valuation_is_constant_on_a_cube_root_progression(self):
        # The early native test acts on r modulo d before walking z=r+j*d.
        # Check this is valid even when d has a cofactor and v5(d)>3.
        for exponent in (3, 4, 5):
            for cofactor in (1, 2, 7):
                gap = cofactor * 5 ** exponent
                modulus = 5 ** (exponent + 1)
                for target in (375, -375):
                    for root in cube_roots_mod(target, gap):
                        expected = (root ** 3 - target) % modulus == 0
                        for step in (-17, -1, 0, 1, 19):
                            z = root + step * gap
                            self.assertEqual((z ** 3 - target) % modulus == 0, expected)


if __name__ == "__main__":
    unittest.main()
