"""Exercise the shared checker on real temporary C++ files."""
from pathlib import Path
import subprocess
import sys
import tempfile
import unittest

CHECKER = Path(sys.argv.pop(1))


class SourceRules(unittest.TestCase):
    def check_source(self, source):
        with tempfile.TemporaryDirectory() as directory:
            root = Path(directory)
            (root / 'include').mkdir()
            (root / 'include/fixture.h').write_text(source, encoding='utf-8')
            return subprocess.run([sys.executable, str(CHECKER), str(root)],
                                  capture_output=True, text=True)

    def test_balanced_conditions_and_lexical_exclusions(self):
        result = self.check_source('''
// if (not_code) no_braces();
constexpr auto text = R"abc(#if A if (x) y(); )abc";
void f() { if (test([] { return true; })) { g(); } else if (a) { h(); }
for (auto x : values) { use(x); }
do { if (ready()) { do { g(); } while (inner()); } } while (again()); }
''')
        self.assertEqual(result.returncode, 0, result.stderr)

    def test_every_control_body_requires_braces(self):
        for statement in ('if (a) f();', 'for (;;) f();', 'while (a) f();',
                          'if (a) {} else f();', 'do f(); while (a);'):
            with self.subTest(statement=statement):
                result = self.check_source('void f() { ' + statement + ' }')
                self.assertNotEqual(result.returncode, 0)
                self.assertIn('unbraced', result.stderr)

    def test_while_after_unrelated_block_requires_braces(self):
        result = self.check_source('void f() { if (a) {} while (b); }')
        self.assertNotEqual(result.returncode, 0)
        self.assertIn('unbraced while', result.stderr)

    def test_conditional_compilation_is_refused(self):
        result = self.check_source('#ifdef PLATFORM\n#endif\n')
        self.assertNotEqual(result.returncode, 0)
        self.assertIn('preprocessor conditional', result.stderr)


if __name__ == '__main__':
    unittest.main()
