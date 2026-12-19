import asyncio
import unittest
from types import SimpleNamespace
from unittest.mock import AsyncMock, patch

from app.admin.router import get_system_health
from app.auth.models import UserRole
from app.coding_lab.sandbox import run_python_sandbox
from app.core.redis import _InMemoryRedis
from app.devices.companion import (
    _last_spoken_at,
    build_reaction_text,
    speak_to_user_devices,
)
from app.materials.router import _build_study_kit
from app.mqtt.client import mqtt_service
from app.mqtt.voice_events import register_voice_events


class _FakeResult:
    def scalar(self):
        return 7


class _FakeSession:
    async def execute(self, _query):
        return _FakeResult()


class AuditFixesTests(unittest.IsolatedAsyncioTestCase):
    async def test_sandbox_is_non_blocking_and_enforces_timeout(self):
        ticks = 0

        async def ticker():
            nonlocal ticks
            for _ in range(5):
                await asyncio.sleep(0.05)
                ticks += 1

        sandbox_task = asyncio.create_task(
            run_python_sandbox(
                code="import time\ntime.sleep(0.3)\nprint('ok')",
                test_cases=[],
                expected_output="ok",
                timeout_seconds=3,
            )
        )
        ticker_task = asyncio.create_task(ticker())
        res, _ = await asyncio.gather(sandbox_task, ticker_task)

        self.assertEqual(res["result"], "passed")
        self.assertEqual(res["output"].strip(), "ok")
        self.assertGreaterEqual(ticks, 3)

        timeout_res = await run_python_sandbox(
            code="while True:\n    pass",
            test_cases=[],
            timeout_seconds=1,
        )
        self.assertEqual(timeout_res["result"], "timeout")

    async def test_in_memory_redis_ping(self):
        r = _InMemoryRedis()
        self.assertTrue(await r.ping())

    def test_voice_mqtt_handlers_use_device_prefix(self):
        register_voice_events()
        self.assertIn("device/voice", mqtt_service._handlers)
        self.assertIn("device/voice_start", mqtt_service._handlers)
        self.assertIn("device/voice_end", mqtt_service._handlers)

    async def test_admin_health_masks_sensitive_fields_for_students(self):
        fake_redis = _InMemoryRedis()
        with patch("app.admin.router.get_redis", new=AsyncMock(return_value=fake_redis)):
            student_res = await get_system_health(
                session=_FakeSession(),
                current_user=SimpleNamespace(role=UserRole.STUDENT),
            )
            admin_res = await get_system_health(
                session=_FakeSession(),
                current_user=SimpleNamespace(role=UserRole.ADMIN),
            )

        self.assertTrue(student_res["services"]["redis"]["ok"])
        self.assertEqual(student_res["services"]["mqtt"]["host"], "broker")
        self.assertEqual(student_res["stats"]["users"], 0)
        self.assertEqual(admin_res["stats"]["users"], 7)

    def test_study_kit_generates_flashcards_true_false_and_cloze(self):
        mat = SimpleNamespace(
            id=10,
            title="Berpikir Komputasional",
            education_level="SMP-7",
            summary="Mengenal dekomposisi, pola, abstraksi, dan algoritma.",
            content=(
                "Dekomposisi: memecah masalah kompleks menjadi bagian kecil yang mudah dikelola.\n"
                "Algoritma adalah urutan langkah logis yang digunakan untuk menyelesaikan persoalan.\n"
                "Abstraksi dapat membantu kita fokus pada informasi penting dan mengabaikan detail tidak relevan.\n"
                "Pengenalan pola digunakan untuk menemukan kesamaan antar masalah agar solusi lebih efisien."
            ),
        )
        kit = _build_study_kit(mat, [])
        self.assertTrue(len(kit["audio_script"]) > 20)
        self.assertTrue(len(kit["flashcards"]) >= 1)
        self.assertTrue(len(kit["true_false_cards"]) >= 2)
        self.assertTrue(len(kit["cloze_cards"]) >= 1)
        for cloze in kit["cloze_cards"]:
            self.assertIn(cloze["answer"], cloze["options"])
            self.assertEqual(len(cloze["options"]), 4)

    async def test_companion_reaction_builds_text_and_publishes_with_cooldown(self):
        msg = build_reaction_text(
            "study_wrong",
            user_name="Budi Santoso",
            detail="Seharusnya menggunakan **print()**.",
        )
        self.assertIn("Budi", msg)
        self.assertNotIn("**", msg)

        class _OnlineDevicesSession:
            async def execute(self, _q):
                class _R:
                    def scalars(self):
                        return self
                    def all(self):
                        return ["NARA-001"]
                return _R()

        _last_spoken_at.clear()
        with patch(
            "app.devices.companion.mqtt_service.publish",
            new=AsyncMock(return_value=True),
        ) as pub:
            sent1 = await speak_to_user_devices(_OnlineDevicesSession(), 42, msg, cooldown_sec=5.0)
            sent2 = await speak_to_user_devices(_OnlineDevicesSession(), 42, msg, cooldown_sec=5.0)
            sent3 = await speak_to_user_devices(_OnlineDevicesSession(), 42, msg, cooldown_sec=5.0, force=True)

        self.assertEqual(sent1, 1)
        self.assertEqual(sent2, 0)  # blocked by cooldown
        self.assertEqual(sent3, 1)  # bypassed with force=True
        self.assertEqual(pub.await_count, 2)


if __name__ == "__main__":
    unittest.main()
