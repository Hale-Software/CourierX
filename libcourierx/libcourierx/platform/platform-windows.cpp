#include "platform.h"

#include <windows.h>
#include <shlobj.h>
#include <comdef.h>
#include <Wbemidl.h>


bool isRunningAsAdmin()
{
    BOOL isAdmin = FALSE;
    PSID administratorsGroup = NULL;

    SID_IDENTIFIER_AUTHORITY ntAuthority = SECURITY_NT_AUTHORITY;
    if (AllocateAndInitializeSid(&ntAuthority, 2, SECURITY_BUILTIN_DOMAIN_RID,
        DOMAIN_ALIAS_RID_ADMINS, 0, 0, 0, 0, 0, 0,
        &administratorsGroup)) {
        CheckTokenMembership(NULL, administratorsGroup, &isAdmin);
        FreeSid(administratorsGroup);
    }
    return isAdmin == TRUE;
}

bool isMicrosoftDefenderActive()
{
    HRESULT hr = CoInitializeEx(0, COINIT_MULTITHREADED);
    if (FAILED(hr) && hr != RPC_E_CHANGED_MODE) {
        qCritical() << "Failed to initialize COM library.";
        return false;
    }

    hr = CoInitializeSecurity(NULL, -1, NULL, NULL, RPC_C_AUTHN_LEVEL_DEFAULT,
        RPC_C_IMP_LEVEL_IMPERSONATE, NULL, EOAC_NONE, NULL);
    if (FAILED(hr) && hr != RPC_E_TOO_LATE) {
        CoUninitialize();
        return false;
    }

    IWbemLocator *pLoc = NULL;
    hr = CoCreateInstance(CLSID_WbemLocator, 0, CLSCTX_INPROC_SERVER, IID_IWbemLocator, (LPVOID *)&pLoc);
    if (FAILED(hr)) {
        CoUninitialize();
        return false;
    }

    IWbemServices *pSvc = NULL;
    // SecurityCenter2 is the correct namespace for desktop antivirus status
    hr = pLoc->ConnectServer(_bstr_t(L"ROOT\\SecurityCenter2"), NULL, NULL, 0, NULL, 0, 0, &pSvc);
    if (FAILED(hr)) {
        pLoc->Release();
        CoUninitialize();
        return false;
    }

    hr = CoSetProxyBlanket(pSvc, RPC_C_AUTHN_WINNT, RPC_C_AUTHZ_NONE, NULL,
        RPC_C_AUTHN_LEVEL_CALL, RPC_C_IMP_LEVEL_IMPERSONATE, NULL, EOAC_NONE);
    if (FAILED(hr)) {
        pSvc->Release();
        pLoc->Release();
        CoUninitialize();
        return false;
    }

    IEnumWbemClassObject* pEnumerator = NULL;
    bstr_t query("SELECT * FROM AntiVirusProduct");
    hr = pSvc->ExecQuery(_bstr_t("WQL"), query, WBEM_FLAG_FORWARD_ONLY | WBEM_FLAG_RETURN_IMMEDIATELY, NULL, &pEnumerator);

    if (FAILED(hr)) {
        pSvc->Release();
        pLoc->Release();
        CoUninitialize();
        return false;
    }

    IWbemClassObject *pclsObj = NULL;
    ULONG uReturn = 0;
    bool isDefenderActive = false;

    while (pEnumerator) {
        hr = pEnumerator->Next(WBEM_INFINITE, 1, &pclsObj, &uReturn);
        if (0 == uReturn) break;

        VARIANT vtProp;
        // Check the product name
        hr = pclsObj->Get(L"displayName", 0, &vtProp, 0, 0);
        QString displayName = QString::fromWCharArray(vtProp.bstrVal);
        VariantClear(&vtProp);

        if (displayName.contains("Windows Defender", Qt::CaseInsensitive) ||
            displayName.contains("Microsoft Defender", Qt::CaseInsensitive)) {

            // productState contains bits for real-time protection and enabled status
            hr = pclsObj->Get(L"productState", 0, &vtProp, 0, 0);
            int productState = vtProp.intVal;
            VariantClear(&vtProp);

            // Bitmask breakdown for Center2:
            // 0x1000 = Antivirus is active/running
            // 0x0010 = Real-time protection is enabled
            bool isActive = (productState & 0x1000);
            bool isRealTimeOn = (productState & 0x0010);

            if (isActive && isRealTimeOn) {
                isDefenderActive = true;
                pclsObj->Release();
                break;
            }
        }
        pclsObj->Release();
    }

    pEnumerator->Release();
    pSvc->Release();
    pLoc->Release();
    CoUninitialize();

    return isDefenderActive;
}

void logDeviceInfo()
{
    QString osStr = QString("OS: %1 (%2)")
                        .arg(QSysInfo::prettyProductName())
                        .arg(QSysInfo::kernelType() + " " + QSysInfo::kernelVersion());

    QString cpuStr = QString("CPU Architecture: %1 (Build: %2)")
    .arg(QSysInfo::currentCpuArchitecture())
    .arg(QSysInfo::buildCpuArchitecture());

    QString threadStr = QString("Logical Cores: %1")
    .arg(QThread::idealThreadCount());

    QString screenStr = "Display: Unknown";
    if (QScreen *primaryScreen = QGuiApplication::primaryScreen()) {
        QRect geometry = primaryScreen->geometry();
        screenStr = QString("Display: %1x%2 @ %3Hz")
        .arg(geometry.width())
        .arg(geometry.height())
        .arg(primaryScreen->refreshRate());
    }

    QStorageInfo storage(QDir::currentPath());
    QString storageStr = QString("Storage: %1 GB Free / %2 GB Total")
    .arg(storage.bytesAvailable() / (1024 * 1024 * 1024))
    .arg(storage.bytesTotal() / (1024 * 1024 * 1024));

    // Elevation and antivirus status matter for support triage -- a chunk of
    // file-permission/keychain issues only reproduce under one or the other,
    // so log them alongside the rest of the spec block instead of leaving
    // these two already-written functions computed and unused.
    const QString adminStr = QString("Running Elevated: %1").arg(isRunningAsAdmin() ? "Yes" : "No");
    const QString defenderStr = QString("Windows Defender Active: %1").arg(isMicrosoftDefenderActive() ? "Yes" : "No");

    QString finalSpecLog = QString("\n--- DEVICE SPECIFICATIONS ---\n%1\n%2\n%3\n%4\n%5\n%6\n%7\n-----------------------------")
    .arg(osStr, cpuStr, threadStr, screenStr, storageStr, adminStr, defenderStr);

    qCDebug(logCore) << finalSpecLog;
}
