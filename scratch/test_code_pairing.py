import asyncio
from playwright.async_api import async_playwright

async def main():
    async with async_playwright() as p:
        browser = await p.chromium.launch(
            headless=True,
            executable_path="/usr/bin/google-chrome",
            args=["--no-sandbox", "--disable-gpu", "--disable-dev-shm-usage"]
        )
        context = await browser.new_context(viewport={"width": 1050, "height": 750})
        page = await context.new_page()

        await page.goto("http://127.0.0.1:1420/settings.html#account")
        await page.evaluate("""() => {
            localStorage.setItem("nara-auth-token", "jwt-token-active-siswa");
            localStorage.setItem("nara-user", JSON.stringify({
                id: 1,
                name: "Ahmad Siswa",
                email: "ahmad@siswa.nara.id",
                role: "STUDENT",
                education_level: "SMP"
            }));
            localStorage.setItem("nara-device-id", "NARA-000001");
        }""")
        await page.reload()
        await page.wait_for_timeout(1000)

        # 1. Capture initial account page with code pairing card
        await page.screenshot(path="scratch/code_pairing_initial.png")
        print("Captured initial pairing card screenshot")

        # 2. Click "⚡ Minta Kode Simulasi Konsol"
        print("Requesting simulated code from console...")
        await page.click("button:has-text('Minta Kode Simulasi')")
        await page.wait_for_timeout(600)
        await page.screenshot(path="scratch/code_pairing_requested.png")
        print("Captured simulated code requested screenshot")

        # 3. Click "Tautkan Konsol 🔗"
        print("Clicking Tautkan Konsol...")
        await page.click("button:has-text('Tautkan Konsol')")
        await page.wait_for_timeout(800)
        await page.screenshot(path="scratch/code_pairing_success.png")
        print("Captured pairing success screenshot")

        await browser.close()

if __name__ == "__main__":
    asyncio.run(main())
