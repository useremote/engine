// SPDX-License-Identifier: GPL-3.0-or-later
// Adapted from linckosz/moonlight-web tests by Poyrazkalender (6e95f38d)
// and Bruno Martin (80f54091).
import assert from 'node:assert/strict';
import test from 'node:test';

test('Android desktop agents and Linux touch devices', async (t) => {
    const nav = { userAgent: 'Mozilla/5.0 (X11; Linux x86_64) Chrome/130', maxTouchPoints: 10 };
    const original = Object.getOwnPropertyDescriptor(globalThis, 'navigator');
    t.after(() => {
        if (original) Object.defineProperty(globalThis, 'navigator', original);
        else delete globalThis.navigator;
        delete globalThis.window;
        delete globalThis.document;
    });
    Object.defineProperty(globalThis, 'navigator', { configurable: true, value: nav });
    globalThis.window = { navigator: nav, matchMedia: () => ({ matches: false }) };
    globalThis.document = {};
    nav.userAgentData = { platform: 'Android', mobile: false };
    const browser = await import('./BrowserDetect.js');
    assert.equal(browser.IS_HANDHELD, true);
    assert.equal(browser.IS_ANDROID, true);
    const type = () => browser.detectPlatform().type;
    assert.equal(type(), 'tablet');
    nav.maxTouchPoints = 0;
    assert.equal(type(), 'desktop'); // Non-touch Android TV with a desktop agent
    nav.maxTouchPoints = 5;
    nav.userAgentData.mobile = true;
    assert.equal(type(), 'mobile');
    delete nav.userAgentData;
    assert.equal(browser.detectAndroid(nav), false);
    window.matchMedia = q => ({ matches: q === '(hover: hover)' });
    assert.equal(type(), 'desktop');
    window.matchMedia = q => ({ matches: q === '(pointer: coarse)' });
    assert.equal(type(), 'tablet');
    nav.userAgent = 'Mozilla/5.0 (X11; CrOS x86_64) Chrome/130';
    assert.equal(type(), 'desktop');
});
