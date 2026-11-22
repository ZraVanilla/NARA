import asyncio
from playwright.async_api import async_playwright

async def run():
    async with async_playwright() as p:
        browser = await p.chromium.launch(
            headless=True,
            executable_path="/usr/bin/google-chrome",
            args=["--no-sandbox", "--disable-gpu", "--disable-dev-shm-usage"]
        )
        context = await browser.new_context(viewport={"width": 1440, "height": 900})
        page = await context.new_page()

        # Step 1: Open website & clear any previous session
        await page.goto("http://localhost:5173")
        await page.evaluate("() => localStorage.clear()")
        await page.reload()
        await page.wait_for_timeout(1000)

        # Step 2: Login as newly registered student "Ahmad Maulana" (SD - Kelas 5)
        # Click login or fill credentials
        # Check if auth modal or login form is present
        login_btn = page.locator("button:has-text('Masuk'), button:has-text('Login')")
        if await login_btn.count() > 0:
            await login_btn.first.click()
            await page.wait_for_timeout(500)

        # Fill login form
        email_input = page.locator("input[type='email']")
        password_input = page.locator("input[type='password']")
        if await email_input.count() > 0:
            await email_input.fill("ahmad@siswa.nara.id")
            await password_input.fill("Password123!")
            submit_btn = page.locator("button:has-text('Masuk ke Platform')")
            await submit_btn.click()
            await page.wait_for_timeout(3500)

        # Take screenshot of Dashboard for Ahmad Maulana
        await page.screenshot(path="/home/zra/.gemini/antigravity-cli/brain/3fb1ecce-b9c4-4d45-8252-7be4e1ecc9ff/dynamic_fresh_01_dashboard.png")
        print("Captured: dynamic_fresh_01_dashboard.png")

        # Step 3: Check texts on dashboard
        content = await page.content()
        has_ahmad = "Ahmad Maulana" in content
        has_sd5 = "SD - Kelas 5" in content
        has_0xp = "0 XP" in content
        has_0jam = "0.0 Jam" in content
        has_0persen = "Progres: 0% · Misi Perdana" in content
        has_belum_terhubung = "BELUM TERHUBUNG" in content
        has_0_teman = "0 Teman" in content

        print(f"User Name Ahmad Maulana: {has_ahmad}")
        print(f"Grade SD - Kelas 5: {has_sd5}")
        print(f"XP starts at 0 XP: {has_0xp}")
        print(f"Study time starts at 0.0 Jam: {has_0jam}")
        print(f"Spotlight starts at 0%: {has_0persen}")
        print(f"Console says BELUM TERHUBUNG: {has_belum_terhubung}")
        print(f"Social rail says 0 Teman: {has_0_teman}")

        # Step 4: Click the '+' or Friends Hub trigger on the right rail to open drawer
        friends_btn = page.locator("button[title='Daftar Teman & Komunitas Belajar'], button[title='Tambah Teman Pertama']")
        if await friends_btn.count() > 0:
            await friends_btn.first.click()
            await page.wait_for_timeout(1000)
            await page.screenshot(path="/home/zra/.gemini/antigravity-cli/brain/3fb1ecce-b9c4-4d45-8252-7be4e1ecc9ff/dynamic_fresh_02_friends_drawer_empty.png")
            print("Captured: dynamic_fresh_02_friends_drawer_empty.png")

            # Click "Tambah Teman" tab
            add_tab = page.locator("button:has-text('Tambah Teman')")
            if await add_tab.count() > 0:
                await add_tab.click()
                await page.wait_for_timeout(800)
                await page.screenshot(path="/home/zra/.gemini/antigravity-cli/brain/3fb1ecce-b9c4-4d45-8252-7be4e1ecc9ff/dynamic_fresh_03_friends_add_tab.png")
                print("Captured: dynamic_fresh_03_friends_add_tab.png")

        await browser.close()

if __name__ == "__main__":
    asyncio.run(run())
