"""Headless browser interaction and responsive layout smoke test."""
from pathlib import Path
from playwright.sync_api import sync_playwright, expect

def main():
    out=Path("web-test-results")
    out.mkdir(exist_ok=True)
    with sync_playwright() as p:
        browser=p.chromium.launch()
        page=browser.new_page(viewport={"width":1280,"height":1000},color_scheme="light")
        errors=[]
        page.on("pageerror",lambda error:errors.append(str(error)))
        page.goto("http://127.0.0.1:8080")
        expect(page.locator("#model-detail")).to_contain_text("추천")
        config=page.request.get("http://127.0.0.1:8080/api/config").json()
        best=config["recommended"]
        for key in ("profile","strategy","nodes","seconds"):
            expect(page.locator("#"+key)).to_have_value(str(best[key]))
        if best["strategy"]=="early33":
            expect(page.locator("#seconds")).to_be_disabled()
        page.screenshot(path=str(out/"desktop-light.png"),full_page=True)
        page.locator("#choose-model").click()
        expect(page.locator("#model-dialog")).to_be_visible()
        page.locator("#model-rows tr").filter(has_text="Warm2").first.get_by_role("button").click()
        expect(page.locator("#strategy")).to_have_value("warm2")
        expect(page.locator("#seconds")).to_be_enabled()
        page.locator("#choose-model").click()
        page.locator("#quick-model").click()
        expect(page.locator("#solve")).to_be_enabled()
        page.locator("#board-input summary").click()
        page.locator("#scramble").fill(" ".join(map(str,list(range(1,24))+[0,24])))
        page.locator("#apply").click()
        page.locator("#solve").click()
        expect(page.locator("#length")).to_have_text("1회",timeout=30000)
        expect(page.locator("#history tr")).to_have_count(1)
        page.locator("#next").click()
        expect(page.locator("#step")).to_have_text("1 / 1")
        page.locator("#restore").click()
        expect(page.locator("#step")).to_have_text("0 / 1")
        expect(page.locator("#play")).to_be_enabled()
        page.locator("#play").click()
        expect(page.locator("#step")).to_have_text("1 / 1")
        page.emulate_media(color_scheme="dark")
        page.set_viewport_size({"width":390,"height":844})
        page.screenshot(path=str(out/"mobile-dark.png"),full_page=True)
        assert page.evaluate("document.documentElement.scrollWidth <= window.innerWidth"),"mobile page overflow"
        assert not errors,errors
        browser.close()
    print("PASS: recommended preset, benchmark selection, native solve, path playback and mobile layout")
if __name__=="__main__":main()
