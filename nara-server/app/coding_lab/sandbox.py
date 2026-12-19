"""Sandboxed code execution — runs user code in isolated subprocess with resource limits.

Security note: This sandbox relies on Python-level resource limits
(subprocess timeout, process isolation). For production, use Docker
sandbox or firecracker. This implementation follows the documented
constraint of NOT executing arbitrary code inside FastAPI directly.
"""
import asyncio
import signal
import subprocess
import tempfile
import os
import json
import time
import sys


def _limit_child_process() -> None:
    """Apply coarse resource limits before running learner code on Unix."""
    try:
        import resource

        resource.setrlimit(resource.RLIMIT_CPU, (6, 6))
        resource.setrlimit(
            resource.RLIMIT_AS,
            (256 * 1024 * 1024, 256 * 1024 * 1024),
        )
        resource.setrlimit(resource.RLIMIT_FSIZE, (2 * 1024 * 1024, 2 * 1024 * 1024))
        resource.setrlimit(resource.RLIMIT_NPROC, (32, 32))
    except (ImportError, OSError, ValueError):
        return


async def run_python_sandbox(
    code: str,
    test_cases: list[dict],
    expected_output: str = "",
    timeout_seconds: int = 5,
) -> dict:
    """Execute Python code in a subprocess sandbox and run test cases.

    Returns: {
        "result": "passed"|"failed"|"timeout"|"error",
        "output": str,
        "error_message": str,
        "passed_count": int,
        "total_count": int,
        "execution_time_ms": int,
        "case_results": [...],
    }
    """
    # Write code + test runner to temp file
    test_runner = _build_test_runner(code, test_cases, expected_output)

    with tempfile.NamedTemporaryFile(
        mode="w", suffix=".py", delete=False, encoding="utf-8"
    ) as f:
        f.write(test_runner)
        tmp_path = f.name

    total = len(test_cases)
    proc = None
    try:
        start = time.perf_counter()
        proc = await asyncio.create_subprocess_exec(
            sys.executable,
            tmp_path,
            stdout=asyncio.subprocess.PIPE,
            stderr=asyncio.subprocess.PIPE,
            env={"PATH": os.environ.get("PATH", ""), "PYTHONIOENCODING": "utf-8"},
            cwd=tempfile.gettempdir(),
            preexec_fn=_limit_child_process if os.name == "posix" else None,
            start_new_session=True,
        )
        try:
            stdout_bytes, stderr_bytes = await asyncio.wait_for(
                proc.communicate(),
                timeout=timeout_seconds,
            )
        except asyncio.TimeoutError:
            try:
                if os.name == "posix" and proc.pid:
                    os.killpg(proc.pid, signal.SIGKILL)
                else:
                    proc.kill()
            except ProcessLookupError:
                pass
            await proc.communicate()
            return {
                "result": "timeout",
                "output": "",
                "error_message": f"Code execution timed out after {timeout_seconds}s",
                "passed_count": 0,
                "total_count": total,
                "execution_time_ms": timeout_seconds * 1000,
                "case_results": [],
            }

        elapsed_ms = int((time.perf_counter() - start) * 1000)

        stdout = stdout_bytes.decode("utf-8", errors="replace") if stdout_bytes else ""
        stderr = stderr_bytes.decode("utf-8", errors="replace") if stderr_bytes else ""

        # Parse JSON result line from stdout (last line)
        case_results = []
        result = "error"
        passed = 0

        output_lines = []
        if stdout.strip():
            for line in stdout.strip().split("\n"):
                line = line.strip()
                if line.startswith('{"test_'):
                    try:
                        case_results.append(json.loads(line))
                    except json.JSONDecodeError:
                        output_lines.append(line)
                else:
                    output_lines.append(line)

        if case_results:
            passed = sum(1 for c in case_results if c.get("passed"))
            result = "passed" if passed == total else "failed"
        elif proc.returncode != 0:
            result = "error"
        elif expected_output:
            output_text = "\n".join(output_lines).strip()
            result = "passed" if output_text == expected_output.strip() else "failed"
            passed = 1 if result == "passed" else 0
            total = 1
        else:
            result = "passed"
            passed = 1
            total = 1

        return {
            "result": result,
            "output": "\n".join(output_lines)[:2000],
            "error_message": stderr[:1000] if stderr else "",
            "passed_count": passed,
            "total_count": total,
            "execution_time_ms": elapsed_ms,
            "case_results": case_results,
        }

    except subprocess.TimeoutExpired:
        return {
            "result": "timeout",
            "output": "",
            "error_message": f"Code execution timed out after {timeout_seconds}s",
            "passed_count": 0,
            "total_count": total,
            "execution_time_ms": timeout_seconds * 1000,
            "case_results": [],
        }
    except Exception as e:
        return {
            "result": "error",
            "output": "",
            "error_message": str(e)[:1000],
            "passed_count": 0,
            "total_count": total,
            "execution_time_ms": 0,
            "case_results": [],
        }
    finally:
        try:
            os.unlink(tmp_path)
        except OSError:
            pass


def _build_test_runner(code: str, test_cases: list[dict], expected_output: str = "") -> str:
    """Wrap user code + test harness into a single Python script."""

    safe_globals = {"__builtins__": __builtins__}

    test_lines = []
    for i, tc in enumerate(test_cases):
        test_lines.append(f'print(json.dumps({{"test_{i}": {{')

        # Build input variables
        if tc.get("input", ""):
            test_lines.append(
                f'  "input": {{"match": repr(globals().get({json.dumps(tc["input"])}))}},'
            )

        # Expected output
        expected = tc.get("expected_output", "")
        test_lines.append(
            f'  "expected_output": {json.dumps(expected)},'
        )

        test_lines.append(f'  "test_index": {i}')
        test_lines.append("}, ")

        # Actual check
        test_lines.append(f'"passed": ')
        if tc.get("assert_expr"):
            test_lines.append(f"bool({tc['assert_expr']})")
        elif expected:
            test_lines.append(
                f"str(result).strip() == {json.dumps(str(expected).strip())}"
            )
        else:
            test_lines.append("True")

        test_lines.append("}))")

    return (
        "import json\n"
        "import sys\n"
        "import traceback\n"
        "import io\n"
        "\n"
        "# Capture stdout\n"
        "_captured = io.StringIO()\n"
        "_original_stdout = sys.stdout\n"
        "sys.stdout = _captured\n"
        "\n"
        "# --- User Code ---\n"
        f"{code}\n"
        "# --- End User Code ---\n"
        "\n"
        "sys.stdout = _original_stdout\n"
        "_stdout_text = _captured.getvalue()\n"
        "\n"
        "# Echo user code output to real stdout\n"
        "sys.stdout.write(_stdout_text)\n"
        "sys.stdout.flush()\n"
        "\n"
        "# --- Run Tests ---\n"
        "try:\n"
        "    # Use an explicit user result when provided; otherwise compare stdout.\n"
        "    if 'result' not in globals() or result is None:\n"
        "        result = _stdout_text.strip()\n"
        + "\n".join(f"    {line}" for line in test_lines)
        + "\n"
        "except Exception as _e:\n"
        "    print(json.dumps({'error': str(_e), 'traceback': traceback.format_exc()}))\n"
        "    sys.exit(1)\n"
    )
