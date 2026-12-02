import pytest

from .. import assert_extension_id

pytestmark = pytest.mark.asyncio


@pytest.mark.parametrize("variant", ["as-is", "with-whitespace", "without-padding"])
async def test_install_from_base64(bidi_session, install_webextension, extension_data, variant):
    base64_data = extension_data["base64"]
    if variant == "with-whitespace":
        base64_data = " \t\n\r\f" + base64_data[:4] + "\n" + base64_data[4:]
    elif variant == "without-padding":
        base64_data = base64_data.rstrip("=")
    web_extension = await install_webextension(
        extension_data={
            "type": "base64",
            "value": base64_data,
        }
    )
    assert_extension_id(web_extension, extension_data)


async def test_install_from_path(bidi_session, install_webextension, extension_data):
    web_extension = await install_webextension(
        extension_data={
            "type": "path",
            "path": extension_data["path"],
        }
    )
    assert_extension_id(web_extension, extension_data)


async def test_install_from_archive_path(bidi_session, install_webextension, extension_data):
    web_extension = await install_webextension(
        extension_data={
            "type": "archivePath",
            "path": extension_data["archivePath"],
        }
    )
    assert_extension_id(web_extension, extension_data)
