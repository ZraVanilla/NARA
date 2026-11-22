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

        # 1. Click Kurikulum pill
        print("Clicking Kurikulum & Belajar pill...")
        await page.click(".pill:has-text('Kurikulum')")
        await page.wait_for_timeout(600)
        await page.screenshot(path="scratch/card_kurikulum_smooth.png")
        print("Captured Kurikulum smooth screenshot")

        # 2. Click SD level
        print("Switching level to SD...")
        await page.click(".int-card button:has-text('SD')")
        await page.wait_for_timeout(600)
        await page.screenshot(path="scratch/card_kurikulum_sd_smooth.png")
        print("Captured SD level smooth screenshot")

        # 3. Click SMK level
        print("Switching level to SMK...")
        await page.click(".int-card button:has-text('SMK')")
        await page.wait_for_timeout(600)
        await page.screenshot(path="scratch/card_kurikulum_smk_smooth.png")
        print("Captured SMK level smooth screenshot")

        # 4. Click Latihan pill
        print("Clicking Latihan pill...")
        await page.click(".pill:has-text('Latihan')")
        await page.wait_for_timeout(600)
        await page.screenshot(path="scratch/card_latihan_smooth.png")
        print("Captured Latihan smooth screenshot")

        # 5. Answer quiz (click any option button)
        print("Answering quiz option...")
        await page.click(".int-card button:has-text('B.')")
        await page.wait_for_timeout(600)
        await page.screenshot(path="scratch/card_quiz_evaluated_smooth.png")
        print("Captured Quiz evaluated smooth screenshot")

        await browser.close()

if __name__ == "__main__":
    asyncio.run(main())
