import asyncio
from playwright.async_api import async_playwright

async def main():
    async with async_playwright() as p:
        browser = await p.chromium.launch(
            headless=True,
            executable_path="/usr/bin/google-chrome",
            args=["--no-sandbox", "--disable-gpu", "--disable-dev-shm-usage"]
        )
        context = await browser.new_context(viewport={"width": 900, "height": 800})
        page = await context.new_page()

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
        await page.wait_for_timeout(3500)

        # Expand overview
        await page.evaluate("window.island.expand('overview')")
        await page.wait_for_timeout(800)

        # Trigger click on Kurikulum & Belajar via clicking .pill with Kurikulum
        print("Clicking Kurikulum & Belajar pill...")
        await page.click(".pill:has-text('Kurikulum')")
        await page.wait_for_timeout(800)
        await page.screenshot(path="scratch/card_kurikulum_real.png")
        print("Captured Kurikulum card screenshot")

        # Now test clicking "SD" button
        print("Switching level to SD...")
        await page.click("button:has-text('SD')")
        await page.wait_for_timeout(800)
        await page.screenshot(path="scratch/card_kurikulum_sd.png")
        print("Captured SD level screenshot")

        # Now test clicking "Latihan & Kuis" pill
        print("Clicking Latihan & Kuis pill...")
        await page.click(".pill:has-text('Latihan')")
        await page.wait_for_timeout(800)
        await page.screenshot(path="scratch/card_latihan_real.png")
        print("Captured Latihan card screenshot")

        # Click on an answer in quiz (e.g. option A or B)
        print("Clicking quiz answer...")
        await page.click(".int-card button:has-text('A.')")
        await page.wait_for_timeout(800)
        await page.screenshot(path="scratch/card_quiz_evaluated.png")
        print("Captured Quiz evaluated screenshot")

        await browser.close()

if __name__ == "__main__":
    asyncio.run(main())
