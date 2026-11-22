import asyncio
from playwright.async_api import async_playwright

async def main():
    async with async_playwright() as p:
        browser = await p.chromium.launch(
            headless=True,
            executable_path="/usr/bin/google-chrome",
            args=["--no-sandbox", "--disable-gpu", "--disable-dev-shm-usage"]
        )
        context = await browser.new_context(viewport={"width": 900, "height": 700})
        page = await context.new_page()

        # Set localStorage session
        await page.goto("http://127.0.0.1:1420/")
        await page.evaluate("""() => {
            localStorage.setItem("nara-auth-token", "test-token-active");
            localStorage.setItem("nara-user", JSON.stringify({
                id: 1,
                name: "Ahmad Siswa",
                email: "ahmad@example.com",
                role: "STUDENT",
                education_level: "SMP"
            }));
            localStorage.setItem("nara-device-id", "NARA-000001");
        }""")
        await page.reload()
        await page.wait_for_timeout(1000)

        # Trigger island expansion / overview
        await page.mouse.move(450, 15)
        await page.wait_for_timeout(800)
        await page.screenshot(path="scratch/dynamic_island_overview.png")
        print("Captured overview screenshot")

        # Capture entire page
        await page.screenshot(path="scratch/dynamic_full_page.png", full_page=True)
        await browser.close()

if __name__ == "__main__":
    asyncio.run(main())
