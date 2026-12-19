import unittest
from types import SimpleNamespace
from unittest.mock import AsyncMock, patch

from fastapi import FastAPI
from httpx import ASGITransport, AsyncClient

from app.core.database import get_session
from app.devices.learn import router as device_router
from app.media.router import router as media_router


class BookCatalogTests(unittest.IsolatedAsyncioTestCase):
    async def asyncSetUp(self):
        app = FastAPI()
        app.include_router(device_router)
        app.include_router(media_router)
        self.owner = SimpleNamespace(education_level="SMA", grade=10)

        async def session():
            result = SimpleNamespace(one_or_none=lambda: self.owner)
            yield SimpleNamespace(execute=AsyncMock(return_value=result))

        app.dependency_overrides[get_session] = session
        self.client = AsyncClient(transport=ASGITransport(app=app), base_url="http://test")
        self.addAsyncCleanup(self.client.aclose)
        auth = patch("app.devices.auth.settings.DEVICE_AUTH_TOKENS", '{"console":"test-token"}')
        auth.start()
        self.addCleanup(auth.stop)
        self.device = "/api/v1/devices/learn/book-materials"
        self.headers = {"X-NARA-Device-Token": "test-token"}
        self.device_query = {"device_id": "console"}

    async def test_simulator_and_device_share_book_content_and_attribution(self):
        simulator = (await self.client.get("/api/media/kka/materials", params={"level": "SMA-10"})).json()
        console = await self.client.get(self.device, params=self.device_query, headers=self.headers)
        self.assertEqual(console.status_code, 200)
        self.assertEqual(console.json()["education_level"], "SMA-10")
        self.assertEqual([item["id"] for item in console.json()["materials"]],
                         [item["id"] for item in simulator["materials"]])

        first = simulator["materials"][0]
        detail = await self.client.get(f"{self.device}/{first['id']}", params=self.device_query, headers=self.headers)
        self.assertEqual(detail.status_code, 200)
        self.assertEqual(detail.json()["content"], first["content"])
        self.assertEqual(detail.json()["source"], first["source"])
        self.assertEqual(first["source"]["file"], "KELAS 10 SMA.pdf")
        self.assertEqual(first["source"]["pdf_page_start"], 18)
        self.assertEqual(first["source"]["type"], "buku_siswa")

    async def test_unsupported_grade_does_not_inherit_another_grades_book(self):
        self.owner = SimpleNamespace(education_level="SD", grade=4)
        console = await self.client.get(self.device, params=self.device_query, headers=self.headers)
        simulator = await self.client.get("/api/media/kka/materials", params={"level": "SD-4"})
        self.assertEqual(console.json()["materials"], [])
        self.assertEqual(simulator.json()["materials"], [])

    async def test_teacher_module_is_labeled_and_device_routes_require_token(self):
        sample = (await self.client.get("/api/media/kka/materials", params={"level": "SMP-8"})).json()["materials"][0]
        self.assertEqual(sample["source"]["type"], "modul_bimtek_guru")
        self.assertIn("Modul Guru", sample["source_label"])
        for path in (self.device, f"{self.device}/{sample['id']}"):
            self.assertEqual((await self.client.get(path, params=self.device_query)).status_code, 401)
