import asyncio
from playwright.async_api import async_playwright

async def main():
    async with async_playwright() as p:
        browser = await p.chromium.launch(
            headless=True,
            executable_path="/usr/bin/google-chrome",
            args=["--no-sandbox", "--disable-gpu", "--disable-dev-shm-usage"]
        )
        context = await browser.new_context(viewport={"width": 1000, "height": 700})
        page = await context.new_page()

        errors = []
        page.on("pageerror", lambda err: errors.append(str(err)))
        page.on("console", lambda msg: print(f"[{msg.type}] {msg.text}"))

        print("Navigating to http://127.0.0.1:1420/settings.html...")
        await page.goto("http://127.0.0.1:1420/settings.html")
        await page.wait_for_timeout(1500)

        await page.screenshot(path="scratch/settings_page_direct.png")
        print("Captured settings screenshot")
        print(f"Errors encountered: {errors}")

        await browser.close()

if __name__ == "__main__":
    asyncio.run(main())
