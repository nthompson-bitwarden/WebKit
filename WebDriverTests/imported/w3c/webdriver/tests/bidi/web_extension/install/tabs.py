import json
from urllib.parse import urlsplit

import pytest

from tests.support.sync import AsyncPoll
from webdriver.bidi.modules.script import ContextTarget

pytestmark = pytest.mark.asyncio


@pytest.fixture
def tab_query_extension(tmp_path, inline):
    match_pattern = f"*://{urlsplit(inline('')).hostname}/*"
    (tmp_path / "manifest.json").write_text(json.dumps({
        "manifest_version": 3,
        "name": "Query automation tabs",
        "version": "1.0",
        "permissions": ["tabs"],
        "host_permissions": [match_pattern],
        "background": {"scripts": ["background.js"], "service_worker": "background.js"},
        "content_scripts": [{"matches": [match_pattern], "js": ["content.js"]}],
    }), encoding="utf-8")
    (tmp_path / "background.js").write_text("""
        const extension = globalThis.browser ?? globalThis.chrome;
        extension.runtime.onMessage.addListener((message, sender, sendResponse) => {
            extension.tabs.query({}).then(tabs => {
                sendResponse(tabs.map(({ id, windowId, url }) => ({ id, windowId, url })));
            });
            return true;
        });
    """, encoding="utf-8")
    (tmp_path / "content.js").write_text("""
        const extension = globalThis.browser ?? globalThis.chrome;
        extension.runtime.sendMessage("query tabs").then(tabs => {
            document.documentElement.dataset.extensionTabs = JSON.stringify(tabs);
        }, error => {
            document.documentElement.dataset.extensionTabs = JSON.stringify({ error: String(error) });
        });
    """, encoding="utf-8")
    return {"type": "path", "path": str(tmp_path)}


@pytest.mark.parametrize("context_type", ["tab", "window"])
async def test_installed_extension_sees_automation_tabs(
    bidi_session, top_context, inline, install_webextension, tab_query_extension, context_type
):
    original_context = top_context["context"]
    await install_webextension(extension_data=tab_query_extension)

    async def query_tabs(probe_url):
        await bidi_session.browsing_context.navigate(
            context=original_context, url=probe_url, wait="complete"
        )

        async def read_extension_result(session):
            result = await session.script.evaluate(
                expression="document.documentElement.dataset.extensionTabs",
                target=ContextTarget(original_context),
                await_promise=False,
            )
            return result.get("value", "")

        raw_result = await AsyncPoll(bidi_session, timeout=5, message="Extension did not report its tabs").until(
            read_extension_result
        )
        tabs = json.loads(raw_result)
        assert isinstance(tabs, list), tabs
        return {tab.get("url"): tab for tab in tabs}

    original_url = inline("<p>Original context before creating another context</p>")
    original_tab = (await query_tabs(original_url))[original_url]

    created = await bidi_session.browsing_context.create(
        type_hint=context_type, reference_context=original_context
    )
    added_context = created["context"]
    added_url = inline("<p>New context</p>")
    try:
        await bidi_session.browsing_context.navigate(
            context=added_context, url=added_url, wait="complete"
        )
        probe_url = inline("<p>Original context while the new context is open</p>")
        tabs = await query_tabs(probe_url)
        assert tabs[probe_url]["id"] == original_tab["id"]
        assert tabs[added_url]["id"] != original_tab["id"]
        if context_type == "tab":
            assert tabs[added_url]["windowId"] == original_tab["windowId"]
        else:
            assert tabs[added_url]["windowId"] != original_tab["windowId"]
    finally:
        await bidi_session.browsing_context.close(context=added_context)

    probe_url = inline("<p>Original context after closing the new context</p>")
    tabs = await query_tabs(probe_url)
    assert tabs[probe_url]["id"] == original_tab["id"]
    assert added_url not in tabs
