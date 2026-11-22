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

        await page.goto("http://127.0.0.1:1420/")
        await page.wait_for_timeout(3500)
        await page.evaluate("window.island.expand('overview')")
        await page.wait_for_timeout(600)

        # Listen for popup / new page
        new_page_promise = context.wait_for_event("page")

        # Click the Gear button in the header
        print("Clicking Gear button in header...")
        await page.click("button[title*='Settings'], button[title*='settings']")

        try:
            settings_page = await asyncio.wait_for(new_page_promise, timeout=3.0)
            print("Settings window opened as popup/tab!")
            await settings_page.wait_for_load_state()
            await settings_page.wait_for_timeout(1000)
            await settings_page.screenshot(path="scratch/settings_opened_from_gear.png")
            print("Captured screenshot of opened settings window!")
        except asyncio.TimeoutError:
            print("Popup was not opened, checking current page navigation...")
            await page.wait_for_timeout(1000)
            await page.screenshot(path="scratch/gear_clicked_fallback.png")

        await browser.close()

if __name__ == "__main__":
    asyncio.run(main())
