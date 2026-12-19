import shutil
import unittest

from fastapi import FastAPI
from httpx import ASGITransport, AsyncClient

from app.auth.dependencies import get_current_user_dependency
from app.materials.book_reader import book_folder, router


class BookReaderTests(unittest.IsolatedAsyncioTestCase):
    async def asyncSetUp(self):
        self.app = FastAPI()
        self.app.include_router(router)
        self.client = AsyncClient(transport=ASGITransport(app=self.app), base_url="http://test")
        self.addAsyncCleanup(self.client.aclose)

    async def test_book_access_requires_a_user(self):
        for path in ("/api/v1/books", "/api/v1/books/sma-10", "/api/v1/books/sma-10/pages/1"):
            self.assertEqual((await self.client.get(path)).status_code, 401)

    @unittest.skipUnless(shutil.which("pdftoppm") and shutil.which("pdfinfo"), "Poppler required")
    async def test_renders_distinct_pages_and_rejects_invalid_page_numbers(self):
        if not (book_folder() / "KELAS 10 SMA.pdf").is_file():
            self.skipTest("Local book PDF required")
        async def user():
            return object()

        self.app.dependency_overrides[get_current_user_dependency] = user
        catalog = await self.client.get("/api/v1/books")
        self.assertTrue(any(book["id"] == "sma-10" for book in catalog.json()["books"]))
        detail = (await self.client.get("/api/v1/books/sma-10")).json()
        self.assertEqual(detail["page_count"], 320)

        first = await self.client.get("/api/v1/books/sma-10/pages/1")
        second = await self.client.get("/api/v1/books/sma-10/pages/2")
        for response in (first, second):
            self.assertEqual(response.status_code, 200)
            self.assertEqual(response.headers["content-type"], "image/jpeg")
            self.assertTrue(response.content.startswith(b"\xff\xd8"))
        self.assertNotEqual(first.content, second.content)
        for path in ("sma-10/pages/0", "sma-10/pages/321", "unknown/pages/1"):
            self.assertEqual((await self.client.get(f"/api/v1/books/{path}")).status_code, 404)
