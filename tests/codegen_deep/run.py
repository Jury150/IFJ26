#!/usr/bin/env python3
"""Compile IFJ26 sources and compare interpreter exit codes and exact bytes."""

import argparse
import difflib
import fnmatch
import json
import os
from pathlib import Path
import subprocess
import sys
import tempfile


SUITE = Path(__file__).resolve().parent
REPO = SUITE.parent.parent


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--case", action="append", default=[], help="Case name/glob; repeatable")
    parser.add_argument("--timeout", type=float, default=30, help="Seconds per process")
    parser.add_argument("--image", default=os.environ.get("IFJ26_INTERPRETER_IMAGE", "ifj26-interpreter"))
    args = parser.parse_args()
    if args.timeout <= 0:
        parser.error("--timeout must be positive")

    cases = json.loads((SUITE / "cases.json").read_text(encoding="utf-8"))
    names = [case["name"] for case in cases]
    if len(names) != len(set(names)):
        parser.error("Duplicate case names")
    if args.case:
        cases = [case for case in cases if any(fnmatch.fnmatchcase(case["name"], p) for p in args.case)]
    if not cases:
        parser.error("No matching test cases")

    try:
        build = subprocess.run(["make"], cwd=REPO, timeout=args.timeout)
    except (OSError, subprocess.TimeoutExpired) as error:
        print(f"BUILD FAILED: {error}", file=sys.stderr)
        return 2
    if build.returncode:
        return 2
    try:
        docker = subprocess.run(["docker", "info", "--format", "{{.ServerVersion}}"],
                                capture_output=True, timeout=args.timeout)
    except (OSError, subprocess.TimeoutExpired) as error:
        print(f"Docker unavailable: {error}", file=sys.stderr)
        return 2
    if docker.returncode:
        print(docker.stderr.decode(errors="replace"), file=sys.stderr)
        return 2

    (REPO / "build").mkdir(exist_ok=True)
    output_dir = Path(tempfile.mkdtemp(prefix="codegen-deep.", dir=REPO / "build"))
    print(f"Logs: {output_dir}", flush=True)
    results = []
    for index, case in enumerate(cases):
        case_dir = output_dir / f"{index + 1:03d}-{case['name']}"
        case_dir.mkdir()
        expected = case["stdout"].encode("utf-8")
        expected_status = case.get("exit", 0)
        (case_dir / "expected.out").write_bytes(expected)
        input_bytes = case.get("stdin", "").encode("utf-8")
        (case_dir / "input.in").write_bytes(input_bytes)
        source = SUITE / case["source"]
        (case_dir / "source.scala").write_bytes(source.read_bytes())
        reason = ""
        container = f"ifj26-deep-{os.getpid()}-{index}"
        runtime_status = None
        try:
            compiler = subprocess.run([str(REPO / "ifj26")], input=source.read_bytes(),
                                      capture_output=True, cwd=REPO, timeout=args.timeout)
            (case_dir / "program.ifjcode").write_bytes(compiler.stdout)
            (case_dir / "compiler.stderr").write_bytes(compiler.stderr)
            if compiler.returncode:
                reason = f"compiler exit {compiler.returncode}, expected 0"
            else:
                code = (case_dir / "program.ifjcode").relative_to(REPO).as_posix()
                command = ["docker", "run", "--rm", "-i", "--name", container,
                           "-v", f"{REPO}:/work:ro", "--workdir", "/work", args.image, code]
                interpreter = subprocess.run(command, input=input_bytes, capture_output=True,
                                             cwd=REPO, timeout=args.timeout)
                runtime_status = interpreter.returncode
                (case_dir / "actual.out").write_bytes(interpreter.stdout)
                (case_dir / "interpreter.stderr").write_bytes(interpreter.stderr)
                if runtime_status != expected_status:
                    reason = f"interpreter exit {runtime_status}, expected {expected_status}"
                elif interpreter.stdout != expected:
                    reason = "stdout differs"
                    diff = "".join(difflib.unified_diff(
                        expected.decode("utf-8", errors="backslashreplace").splitlines(keepends=True),
                        interpreter.stdout.decode("utf-8", errors="backslashreplace").splitlines(keepends=True),
                        fromfile="expected", tofile="actual"))
                    (case_dir / "output.diff").write_text(diff, encoding="utf-8")
        except subprocess.TimeoutExpired:
            reason = f"timeout after {args.timeout:g}s"
            # A killed Docker client can leave its container running.
            try:
                subprocess.run(["docker", "rm", "-f", container], capture_output=True, timeout=5)
            except (OSError, subprocess.TimeoutExpired):
                pass
        except OSError as error:
            reason = str(error)

        passed = not reason
        results.append({"name": case["name"], "source": case["source"], "passed": passed,
                        "reason": reason, "runtime_exit": runtime_status, "expected_exit": expected_status})
        print(f"{'PASS' if passed else 'FAIL'} {case['name']}" + (f": {reason}" if reason else ""), flush=True)
        if reason:
            for filename in ("compiler.stderr", "interpreter.stderr", "output.diff"):
                path = case_dir / filename
                if path.exists() and path.stat().st_size:
                    print(path.read_text(encoding="utf-8", errors="backslashreplace")[:1800], flush=True)

    (output_dir / "results.json").write_text(json.dumps(results, indent=2) + "\n", encoding="utf-8")
    passed = sum(result["passed"] for result in results)
    print(f"\n{passed} passed, {len(results) - passed} failed; logs: {output_dir}")
    return 0 if passed == len(results) else 1


if __name__ == "__main__":
    sys.exit(main())
