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

        # Trigger expand overview via javascript window object or click
        await page.evaluate("""() => {
            if ((window).island) {
                (window).island.expand("overview");
            }
        }""")
        await page.wait_for_timeout(1000)

        await page.screenshot(path="scratch/expanded_overview_card.png")
        print("Captured expanded overview screenshot")

        # Now test clicking on "SMA" level in Belajar
        await page.evaluate("""() => {
            const btns = Array.from(document.querySelectorAll('button'));
            const smaBtn = btns.find(b => b.textContent && b.textContent.trim() === 'SMA');
            if (smaBtn) smaBtn.click();
        }""")
        await page.wait_for_timeout(600)
        await page.screenshot(path="scratch/expanded_sma_level.png")
        print("Captured SMA level screenshot")

        # Now test clicking a quiz answer option
        await page.evaluate("""() => {
            const btns = Array.from(document.querySelectorAll('button'));
            const optBtn = btns.find(b => b.textContent && b.textContent.includes('print('));
            if (optBtn) optBtn.click();
        }""")
        await page.wait_for_timeout(600)
        await page.screenshot(path="scratch/expanded_quiz_answered.png")
        print("Captured quiz answer screenshot")

        await browser.close()

if __name__ == "__main__":
    asyncio.run(main())
