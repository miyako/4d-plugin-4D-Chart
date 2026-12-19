#!/usr/bin/env python3
"""Run the canonical pipeline regression suites in this plugin repository.

The suites come from miyako/4d-plugin-template. A few of them assert properties of the
canonical source repository itself and cannot hold in a plugin repository that carries
the canonical sources; those are excluded here, by exact test id, with the reason.
"""

import sys
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]

CANONICAL_REPOSITORY_ONLY = {
    # Asserts that .github/workflows holds only canonical-checks.yml; a plugin repository
    # also holds its generated Bump version / Build and Test / Build workflows.
    "test_pipeline_generation.PipelineGenerationTests.test_exactly_three_inert_canonical_workflows":
        "plugin repository holds generated workflows",
    # Prepare the separate example delivery from a commit that exists only in the
    # canonical repository's history.
    "test_example_update.ExampleUpdateTests.test_existing_output_is_never_overwritten":
        "needs canonical example commit f8e20f05",
    "test_example_update.ExampleUpdateTests.test_real_example_preserves_methods_manifest_and_header":
        "needs canonical example commit f8e20f05",
}


def filtered(suite):
    for test in suite:
        if isinstance(test, unittest.TestSuite):
            yield from filtered(test)
        elif test.id() in CANONICAL_REPOSITORY_ONLY:
            print(f"excluded {test.id()}: {CANONICAL_REPOSITORY_ONLY[test.id()]}")
        else:
            yield test


def main():
    suite = unittest.defaultTestLoader.discover(str(ROOT / "scripts/tests"), pattern="test_*.py",
                                                top_level_dir=str(ROOT / "scripts/tests"))
    tests = unittest.TestSuite(filtered(suite))
    result = unittest.TextTestRunner(verbosity=1).run(tests)
    sys.exit(0 if result.wasSuccessful() else 1)


if __name__ == "__main__":
    main()
