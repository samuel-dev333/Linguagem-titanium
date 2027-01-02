import unittest

import titanium


class TitaniumABITests(unittest.TestCase):
    def test_abi_major(self):
        self.assertEqual(titanium.version()["abi_major"], 27)

    def test_valid_source(self):
        titanium.validate('print("Python TABI");')

    def test_invalid_source(self):
        with self.assertRaises(ValueError):
            titanium.validate('print("broken);')


if __name__ == "__main__":
    unittest.main()
