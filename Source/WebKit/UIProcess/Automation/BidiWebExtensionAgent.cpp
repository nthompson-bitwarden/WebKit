/*
 * Copyright (C) 2026 Ned Thompson <nathom791@gmail.com>
 *
 * Redistribution and use in source and binary forms, with or without
 * modification, are permitted provided that the following conditions
 * are met:
 * 1. Redistributions of source code must retain the above copyright
 *    notice, this list of conditions and the following disclaimer.
 * 2. Redistributions in binary form must reproduce the above copyright
 *    notice, this list of conditions and the following disclaimer in the
 *    documentation and/or other materials provided with the distribution.
 *
 * THIS SOFTWARE IS PROVIDED BY APPLE INC. AND ITS CONTRIBUTORS ``AS IS''
 * AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO,
 * THE IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR
 * PURPOSE ARE DISCLAIMED. IN NO EVENT SHALL APPLE INC. OR ITS CONTRIBUTORS
 * BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR
 * CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF
 * SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR PROFITS; OR BUSINESS
 * INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY, WHETHER IN
 * CONTRACT, STRICT LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE)
 * ARISING IN ANY WAY OUT OF THE USE OF THIS SOFTWARE, EVEN IF ADVISED OF
 * THE POSSIBILITY OF SUCH DAMAGE.
 */

#include "config.h"
#include "BidiWebExtensionAgent.h"

#if ENABLE(WEBDRIVER_BIDI)

#include "AutomationProtocolObjects.h"
#include "WebAutomationSession.h"
#include "WebAutomationSessionMacros.h"
#include "WebDriverBidiProtocolObjects.h"
#include <wtf/FileSystem.h>
#include <wtf/TZoneMallocInlines.h>
#include <wtf/text/Base64.h>

namespace WebKit {

using namespace Inspector;

WTF_MAKE_TZONE_ALLOCATED_IMPL(BidiWebExtensionAgent);

BidiWebExtensionAgent::BidiWebExtensionAgent(WebAutomationSession& session, BackendDispatcher& backendDispatcher)
    : m_session(session)
    , m_webExtensionDomainDispatcher(BidiWebExtensionBackendDispatcher::create(backendDispatcher, this))
{
}

BidiWebExtensionAgent::~BidiWebExtensionAgent() = default;

void BidiWebExtensionAgent::install(Ref<JSON::Object>&& extensionData, CommandCallback<Inspector::Protocol::BidiWebExtension::Extension>&& callback)
{
    RefPtr session = m_session;
    ASYNC_FAIL_WITH_PREDEFINED_ERROR_IF(!session, InternalError);

    using ExtensionDataType = Inspector::Protocol::BidiWebExtension::ExtensionDataType;
    auto type = Inspector::Protocol::WebDriverBidiHelpers::parseEnumValueFromString<ExtensionDataType>(extensionData->getString("type"_s));
    ASYNC_FAIL_WITH_PREDEFINED_ERROR_AND_DETAILS_IF(!type, InvalidParameter, "The parameter 'extensionData.type' must be 'path', 'archivePath', or 'base64'."_s);

    String resource;
    switch (*type) {
    case ExtensionDataType::Path:
    case ExtensionDataType::ArchivePath:
        resource = extensionData->getString("path"_s);
        ASYNC_FAIL_WITH_PREDEFINED_ERROR_AND_DETAILS_IF(resource.isNull(), InvalidParameter, "The parameter 'extensionData.path' must be a string."_s);
        break;
    case ExtensionDataType::Base64:
        resource = extensionData->getString("value"_s);
        ASYNC_FAIL_WITH_PREDEFINED_ERROR_AND_DETAILS_IF(resource.isNull(), InvalidParameter, "The parameter 'extensionData.value' must be a string."_s);
        break;
    }

#if ENABLE(WK_WEB_EXTENSIONS_IN_WEBDRIVER)
    switch (*type) {
    case ExtensionDataType::Path:
        ASYNC_FAIL_WITH_PREDEFINED_ERROR_AND_DETAILS_IF(resource.isEmpty() || FileSystem::fileTypeFollowingSymlinks(resource) != FileSystem::FileType::Directory, UnableToLoadExtension, "The web extension path does not point to a directory."_s);
        session->loadWebExtension(Inspector::Protocol::Automation::WebExtensionResourceOptions::Path, resource, WTF::move(callback));
        return;
    case ExtensionDataType::ArchivePath:
        ASYNC_FAIL_WITH_PREDEFINED_ERROR_AND_DETAILS_IF(resource.isEmpty() || FileSystem::fileTypeFollowingSymlinks(resource) != FileSystem::FileType::Regular, UnableToLoadExtension, "The web extension archive path does not point to a file."_s);
        session->loadWebExtension(Inspector::Protocol::Automation::WebExtensionResourceOptions::ArchivePath, resource, WTF::move(callback));
        return;
    case ExtensionDataType::Base64: {
        // https://infra.spec.whatwg.org/#forgiving-base64-decode
        auto decoded = base64Decode(resource, { Base64DecodeOption::ValidatePadding, Base64DecodeOption::IgnoreWhitespace });
        ASYNC_FAIL_WITH_PREDEFINED_ERROR_AND_DETAILS_IF(!decoded || decoded->isEmpty(), UnableToLoadExtension, "Invalid base64 web extension archive."_s);
        // Re-encode to strip whitespace and normalize padding for platform clients with strict base64 decoders.
        session->loadWebExtension(Inspector::Protocol::Automation::WebExtensionResourceOptions::Base64, base64EncodeToString(*decoded), WTF::move(callback));
        return;
    }
    }
#else
    ASYNC_FAIL_WITH_PREDEFINED_ERROR_AND_DETAILS(NotImplemented, "Web extensions are not supported."_s);
#endif
}

void BidiWebExtensionAgent::uninstall(const Inspector::Protocol::BidiWebExtension::Extension& extension, CommandCallback<void>&& callback)
{
    RefPtr session = m_session;
    ASYNC_FAIL_WITH_PREDEFINED_ERROR_IF(!session, InternalError);

#if ENABLE(WK_WEB_EXTENSIONS_IN_WEBDRIVER)
    session->unloadWebExtension(extension, WTF::move(callback));
#else
    UNUSED_PARAM(extension);
    ASYNC_FAIL_WITH_PREDEFINED_ERROR_AND_DETAILS(NotImplemented, "Web extensions are not supported."_s);
#endif
}

} // namespace WebKit

#endif // ENABLE(WEBDRIVER_BIDI)
