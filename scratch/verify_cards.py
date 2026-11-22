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

        # 1. Click on "Kurikulum & Belajar" pill
        await page.evaluate("""() => {
            const pills = Array.from(document.querySelectorAll('.agent-pill, .pill, [class*="pill"]'));
            const belajarPill = pills.find(p => p.textContent && p.textContent.includes('Kurikulum'));
            if (belajarPill) belajarPill.click();
        }""")
        await page.wait_for_timeout(800)
        await page.screenshot(path="scratch/card_kurikulum_dynamic.png")
        print("Captured Kurikulum card screenshot")

        # 2. Click on "Latihan & Kuis" pill
        await page.evaluate("""() => {
            const pills = Array.from(document.querySelectorAll('.agent-pill, .pill, [class*="pill"]'));
            const latihanPill = pills.find(p => p.textContent && p.textContent.includes('Latihan'));
            if (latihanPill) latihanPill.click();
        }""")
        await page.wait_for_timeout(800)
        await page.screenshot(path="scratch/card_latihan_dynamic.png")
        print("Captured Latihan card screenshot")

        # 3. Click on option "B. print('Halo')" in quiz
        await page.evaluate("""() => {
            const btns = Array.from(document.querySelectorAll('button'));
            const optB = btns.find(b => b.textContent && b.textContent.includes("print("));
            if (optB) optB.click();
        }""")
        await page.wait_for_timeout(800)
        await page.screenshot(path="scratch/card_quiz_feedback.png")
        print("Captured Quiz feedback screenshot")

        # 4. Click on "AI Tutor" pill
        await page.evaluate("""() => {
            const pills = Array.from(document.querySelectorAll('.agent-pill, .pill, [class*="pill"]'));
            const tutorPill = pills.find(p => p.textContent && p.textContent.includes('AI Tutor'));
            if (tutorPill) tutorPill.click();
        }""")
        await page.wait_for_timeout(800)
        await page.screenshot(path="scratch/card_ai_tutor_dynamic.png")
        print("Captured AI Tutor card screenshot")

        await browser.close()

if __name__ == "__main__":
    asyncio.run(main())
