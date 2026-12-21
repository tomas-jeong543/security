"""Regression checks for the educational analysis helpers; no target binary needed."""
import unittest

import perm1
import rvp4_permutation as permutation
import rvp4_api_hash_resolver_corrected as api_hash
import rvp4_module_hash_resolver as module_hash
import hashfunc


class AnalysisTests(unittest.TestCase):
    def test_documented_state(self):
        permutation.run_self_test()

    def test_documented_permutation(self):
        table, _ = perm1.generate_perm1(0x0B5860F65C1EC6FC)
        expected = bytes.fromhex("0C 08 11 07 06 0D 09 02 0B 04 03 00 01 10 0F 0E 05 12 0A")
        self.assertEqual(bytes(table), expected)
        self.assertEqual(tuple(table), permutation.generate_perm1_from_name("Tomas").perm1)

    def test_normalization(self):
        self.assertEqual(permutation.normalize_name("   Alice   Bob   "), "alice bob")
        for invalid in ("ab", "a" * 25, "a\tb", "ééé"):
            with self.subTest(invalid=invalid), self.assertRaises(ValueError):
                permutation.normalize_name(invalid)

    def test_permutation_invariants(self):
        for name in ("Tomas", "Alice Bob", "John Smith"):
            state = permutation.generate_perm1_from_name(name)
            for text_hash in (0, 0x19F8806B, 0xFFFFFFFF):
                second = permutation.generate_perm2(state.v419, text_hash)
                inverse = permutation.invert_permutation(second)
                mapping = permutation.compose_final_opcode_mapping(state.perm1, second)
                self.assertEqual(sorted(state.perm1), list(range(19)))
                self.assertEqual(sorted(second), list(range(19)))
                self.assertEqual(tuple(second[inverse[i]] for i in range(19)), tuple(range(19)))
                self.assertEqual(mapping, tuple(inverse[opcode] for opcode in state.perm1))

    def test_invalid_permutation(self):
        for invalid in ((0, 0), (0, 2)):
            with self.subTest(invalid=invalid), self.assertRaises(ValueError):
                permutation.invert_permutation(invalid)

    def test_documented_hash_vectors(self):
        self.assertEqual(api_hash.rvp4_name_hash("GetStdHandle"), 0x7A130126)
        self.assertEqual(module_hash.module_name_hash("kernel32.dll"), 0xCFDCAD2E)
        self.assertEqual(module_hash.module_name_hash("KERNEL32.DLL"), 0xCFDCAD2E)
        self.assertEqual(module_hash.module_name_hash("kernel32"), 0xCFDCAD2E)

    def test_invalid_pe(self):
        with self.assertRaises(ValueError):
            hashfunc.parse_sections(b"not a PE file")


if __name__ == "__main__":
    unittest.main()
