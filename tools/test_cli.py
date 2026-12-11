"""Exercise the actual CLI, including bad input and alternate datasets."""
from pathlib import Path
import subprocess
import sys

ROOT = Path(__file__).resolve().parent.parent
BINARY = (ROOT / (sys.argv[1] if len(sys.argv) > 1 else "build/bsai_planner")).resolve()


def run(inputs, expected, args=(), code=0):
    result = subprocess.run(
        [str(BINARY), *args], input=inputs, text=True, capture_output=True,
        cwd=ROOT, timeout=30,
    )
    output = result.stdout + result.stderr
    assert result.returncode == code, (result.returncode, output)
    for text in expected:
        assert text in output, (text, output)
    assert "AddressSanitizer" not in output and "runtime error:" not in output, output
    return output


def main():
    run("1\n2\n5\n3\n3\n4\n38\n5\n5\n6\n0\n", [
        "Loaded 38 courses and 47 prerequisite links.", "CS250", "Total: 17",
        "Total: 11", "Dependents", "Level 6:", "Goodbye.",
    ])
    run("bad\n2x\n999999999999999999999\n99\n2\nno\n999\n5\n-1\n0\n", [
        "Enter a whole number.", "Choose an option from 0 to 7.",
        "Course ID not found.", "Enter zero or a positive number.", "Goodbye.",
    ])
    run("3\n6\n4\n6\n0\n", ["No related courses.", "Total: 0"])
    # EOF must also exit cleanly while waiting at a submenu prompt.
    run("", ["Goodbye."])
    run("2\n", ["Goodbye."])
    run("5\n", ["Goodbye."])
    run("1\n5\n0\n6\n0\n", ["Loaded 0 courses", "No courses loaded.", "No courses to rank."],
        ("data/fixtures/empty_records.csv", "data/fixtures/empty_edges.csv"))
    run("3\n1\n5\n0\n0\n", ["Loaded 1 courses", "Total: 0", "Intro Programming"],
        ("data/fixtures/single_records.csv", "data/fixtures/empty_edges.csv"))
    run("3\n1\n6\n0\n", ["Warning: prerequisite cycle", "Total: 3", "Cannot order courses"],
        ("data/fixtures/small_records.csv", "data/fixtures/cycle_edges.csv"))
    run("0\n", ["Loaded 4 courses and 2 prerequisite links.", "unknown course ID 99"],
        ("data/fixtures/small_records.csv", "data/fixtures/dangling_edges.csv"))
    run("", ["cannot open records file"], ("data/missing.csv", "data/edges.csv"), code=1)
    run("", ["cannot open edges file"], ("data/records.csv", "data/missing.csv"), code=1)
    run("", ["Usage:"], ("unexpected",), code=1)
    run("", ["Usage:"], ("--help",))
    # Demo UX: case-insensitive code lookup, credit total, and eligibility check.
    run("2\ncs250\n4\nAI540\n7\nCS250\nnone\n7\nCS250\nCS212\n7\nCS250\nCS212, MT104\n0\n", [
        "5 | CS250 | Data Structures",
        "Total: 11 prerequisites (37 credits)",
        "Missing direct prerequisite(s):",
        "CS212",
        "MT104",
        "Eligible to enroll!",
        "Goodbye.",
    ])
    run("7\n", ["Goodbye."])
    print("[test_cli] All 16 CLI scenarios passed.")


if __name__ == "__main__":
    main()
