import unittest
from types import SimpleNamespace
from unittest.mock import AsyncMock, patch

from fastapi import HTTPException

from app.coding_lab.router import list_exercises, list_submissions, submit_code
from app.coding_lab.schemas import CodeSubmit
from app.core.config import Settings, settings
from app.devices.auth import is_device_authenticated


class _EmptyResult:
    def scalar(self):
        return 0

    def scalars(self):
        return self

    def all(self):
        return []


class _EmptySession:
    async def execute(self, _query):
        return _EmptyResult()


class CodingLabFeatureFlagTests(unittest.IsolatedAsyncioTestCase):
    def test_execution_is_disabled_by_default(self):
        field = Settings.model_fields["CODING_LAB_EXECUTION_ENABLED"]
        self.assertIs(field.default, False)

    async def test_submit_returns_503_without_running_code_when_disabled(self):
        original = settings.CODING_LAB_EXECUTION_ENABLED
        settings.CODING_LAB_EXECUTION_ENABLED = False
        try:
            with patch(
                "app.coding_lab.router.run_python_sandbox",
                new_callable=AsyncMock,
            ) as run_sandbox:
                with self.assertRaises(HTTPException) as raised:
                    await submit_code(
                        exercise_id=1,
                        body=CodeSubmit(code="print('unsafe')"),
                        session=None,
                        current_user=None,
                    )

                self.assertEqual(raised.exception.status_code, 503)
                self.assertIn("disabled", raised.exception.detail)
                run_sandbox.assert_not_awaited()
        finally:
            settings.CODING_LAB_EXECUTION_ENABLED = original

    async def test_read_only_endpoints_work_when_execution_is_disabled(self):
        original = settings.CODING_LAB_EXECUTION_ENABLED
        settings.CODING_LAB_EXECUTION_ENABLED = False
        try:
            session = _EmptySession()
            exercises = await list_exercises(
                subject=None,
                education_level=None,
                session=session,
                current_user=SimpleNamespace(id=1),
            )
            submissions = await list_submissions(
                exercise_id=None,
                session=session,
                current_user=SimpleNamespace(id=1),
            )

            self.assertEqual(exercises.total, 0)
            self.assertEqual(submissions.total, 0)
        finally:
            settings.CODING_LAB_EXECUTION_ENABLED = original

    def test_configured_device_requires_matching_mqtt_token(self):
        original = settings.DEVICE_AUTH_TOKENS
        settings.DEVICE_AUTH_TOKENS = '{"NARA-000001":"device-secret"}'
        try:
            self.assertTrue(is_device_authenticated("NARA-000001", "device-secret"))
            self.assertFalse(is_device_authenticated("NARA-000001", "wrong"))
            self.assertFalse(is_device_authenticated("NARA-000001", None))
        finally:
            settings.DEVICE_AUTH_TOKENS = original

    def test_empty_device_token_map_keeps_local_development_compatibility(self):
        original = settings.DEVICE_AUTH_TOKENS
        original_env = settings.APP_ENV
        settings.DEVICE_AUTH_TOKENS = "{}"
        settings.APP_ENV = "development"
        try:
            self.assertTrue(is_device_authenticated("NARA-000001", None))
        finally:
            settings.DEVICE_AUTH_TOKENS = original
            settings.APP_ENV = original_env

    def test_production_rejects_empty_device_token_map(self):
        original = settings.DEVICE_AUTH_TOKENS
        original_env = settings.APP_ENV
        settings.DEVICE_AUTH_TOKENS = "{}"
        settings.APP_ENV = "production"
        try:
            self.assertFalse(is_device_authenticated("NARA-000001", None))
        finally:
            settings.DEVICE_AUTH_TOKENS = original
            settings.APP_ENV = original_env


if __name__ == "__main__":
    unittest.main()
