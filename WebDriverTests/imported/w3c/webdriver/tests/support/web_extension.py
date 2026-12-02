import base64
from pathlib import Path
from zipfile import ZipFile

from tests.support.helpers import get_extension_path, get_base64_for_extension_file


EXTENSION_DATA = {
    "firefox": {
        "id": "1FC7D53C-0B0A-49E7-A8C0-47E77496A919@web-platform-tests.org",
        "path": get_extension_path("firefox/unpacked/"),
        "archivePath": get_extension_path("firefox/signed.xpi"),
        "archivePathInvalid": get_extension_path("firefox/invalid.xpi"),
        "archivePathUnsigned": get_extension_path("firefox/unsigned.xpi"),
        "base64": get_base64_for_extension_file("firefox/signed.xpi"),
        "base64Unsigned": get_base64_for_extension_file("firefox/unsigned.xpi"),
    },
    "chrome": {
        "id": None,
        "path": get_extension_path("chrome/unpacked/"),
        "archivePath": get_extension_path("chrome/packed.crx"),
        "archivePathInvalid": get_extension_path("chrome/invalid"),
        "base64": get_base64_for_extension_file("chrome/packed.crx"),
    }
}


def minibrowser_extension_data(tmp_path):
    # The unpacked Chrome fixture is a plain WebExtension manifest. Use a ZIP
    # rather than Chrome's CRX container for the packaged MiniBrowser fixture.
    path = Path(get_extension_path("chrome/unpacked"))
    archive_path = tmp_path / "extension.zip"
    with ZipFile(archive_path, "w") as archive:
        archive.write(path / "manifest.json", "manifest.json")

    invalid_archive_path = tmp_path / "invalid.zip"
    invalid_archive_path.write_bytes(b"Not a ZIP archive")

    return {
        "id": None,
        "path": str(path),
        "archivePath": str(archive_path),
        "archivePathInvalid": str(invalid_archive_path),
        "base64": base64.b64encode(archive_path.read_bytes()).decode("ascii"),
    }
