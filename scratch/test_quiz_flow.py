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
        await page.evaluate("window.island.expand('overview')")
        await page.wait_for_timeout(600)

        # Focus to Latihan
        await page.click(".pill:has-text('Latihan')")
        await page.wait_for_timeout(500)

        # Click the 2nd button (B. MQTT or B. Opsi) inside the optGrid
        clickedText = await page.evaluate("""() => {
            const btns = Array.from(document.querySelectorAll('.int-card button'));
            const bBtn = btns.find(b => b.textContent && b.textContent.startsWith('B.'));
            if (bBtn) {
                bBtn.click();
                return bBtn.textContent;
            }
            return 'not found';
        }""")
        print(f"Clicked button: {clickedText}")
        await page.wait_for_timeout(600)
        await page.screenshot(path="scratch/card_quiz_after_click.png")

        # Now click "Lanjut ➡️"
        nextClicked = await page.evaluate("""() => {
            const btns = Array.from(document.querySelectorAll('.int-card button'));
            const next = btns.find(b => b.textContent && b.textContent.includes('Lanjut'));
            if (next) {
                next.click();
                return next.textContent;
            }
            return 'next not found';
        }""")
        print(f"Clicked next: {nextClicked}")
        await page.wait_for_timeout(600)
        await page.screenshot(path="scratch/card_quiz_question_2.png")

        await browser.close()

if __name__ == "__main__":
    asyncio.run(main())
