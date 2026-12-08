package com.dzullzulianty.aotfreedom

import android.app.Activity
import android.app.ActivityManager
import android.content.BroadcastReceiver
import android.content.Context
import android.content.Intent
import android.content.IntentFilter
import android.graphics.Color
import android.net.Uri
import android.os.Build
import android.os.Bundle
import android.os.PowerManager
import android.os.SystemClock
import android.provider.DocumentsContract
import android.view.Gravity
import android.view.View
import android.widget.ArrayAdapter
import android.widget.Button
import android.widget.LinearLayout
import android.widget.ScrollView
import android.widget.Spinner
import android.widget.TextView
import android.widget.Toast
import java.io.ByteArrayOutputStream
import java.io.IOException

class MainActivity : Activity() {
    private lateinit var inspectionResultView: TextView
    private lateinit var gameFolderStatusView: TextView
    private lateinit var recheckSavedGameButton: Button
    private lateinit var removeSavedGameButton: Button
    private lateinit var shareInspectionButton: Button
    private lateinit var performancePresetSpinner: Spinner
    private lateinit var performanceProfileView: TextView
    private var savedGameTreeUri: Uri? = null
    private var lastGameInspectionReport: String = ""
    private var thermalStatusMonitor: Api29ThermalMonitor? = null
    private var powerSaveReceiverRegistered = false
    private var foregroundMonitoring = false
    private var sustainedPerformanceSupportCode = Int.MIN_VALUE

    private val powerSaveModeReceiver = object : BroadcastReceiver() {
        override fun onReceive(context: Context?, intent: Intent?) {
            if (intent?.action == PowerManager.ACTION_POWER_SAVE_MODE_CHANGED &&
                foregroundMonitoring) {
                refreshPerformanceProfileFromPreferences()
            }
        }
    }

    override fun onCreate(savedInstanceState: Bundle?) {
        super.onCreate(savedInstanceState)

        window.statusBarColor = Color.rgb(7, 17, 31)
        window.navigationBarColor = Color.rgb(7, 17, 31)

        val engineInfo = runCatching { NativeBridge.nativeGetEngineInfo() }
            .getOrElse { "Native engine could not be loaded" }
        val engineStatus = runCatching { NativeBridge.nativeGetEngineStatus() }
            .getOrElse { "JNI bridge unavailable" }
        val hostCpuInfo = runCatching { NativeBridge.nativeGetHostCpuInfo() }
            .getOrElse { "Host CPU capability probe unavailable. Conservative settings must be used." }
        val hostCpuTopology = runCatching { NativeBridge.nativeGetHostCpuTopology() }
            .getOrElse { "CPU topology unavailable. Core classes remain unknown and no affinity changes are applied." }

        setContentView(createDashboard(engineInfo, engineStatus, hostCpuInfo, hostCpuTopology))
    }

    override fun onStart() {
        super.onStart()
        foregroundMonitoring = true

        val initialThermalStatus = readCurrentThermalStatus()
        runCatching {
            NativeBridge.nativeResetThermalSession(
                initialThermalStatus,
                SystemClock.elapsedRealtime()
            )
        }

        registerPowerSaveModeReceiver()
        registerThermalStatusListener()
        refreshPerformanceProfileFromPreferences()
        restoreSavedGameFolder()
    }

    override fun onStop() {
        foregroundMonitoring = false
        runCatching {
            NativeBridge.nativeUpdateThermalSession(
                readCurrentThermalStatus(),
                SystemClock.elapsedRealtime()
            )
        }
        unregisterThermalStatusListener()
        unregisterPowerSaveModeReceiver()
        super.onStop()
    }

    private fun registerPowerSaveModeReceiver() {
        if (powerSaveReceiverRegistered) return
        val filter = IntentFilter(PowerManager.ACTION_POWER_SAVE_MODE_CHANGED)
        val registered = runCatching {
            if (Build.VERSION.SDK_INT >= Build.VERSION_CODES.TIRAMISU) {
                registerReceiver(powerSaveModeReceiver, filter, Context.RECEIVER_NOT_EXPORTED)
            } else {
                @Suppress("DEPRECATION")
                registerReceiver(powerSaveModeReceiver, filter)
            }
        }.isSuccess
        powerSaveReceiverRegistered = registered
    }

    private fun unregisterPowerSaveModeReceiver() {
        if (!powerSaveReceiverRegistered) return
        runCatching { unregisterReceiver(powerSaveModeReceiver) }
        powerSaveReceiverRegistered = false
    }

    private fun registerThermalStatusListener() {
        if (Build.VERSION.SDK_INT < Build.VERSION_CODES.Q || thermalStatusMonitor != null) return
        val powerManager = getSystemService(POWER_SERVICE) as? PowerManager ?: return
        val monitor = Api29ThermalMonitor(powerManager) { status ->
            if (foregroundMonitoring) {
                refreshPerformanceProfileFromPreferences(status)
            }
        }
        if (runCatching { monitor.register() }.isSuccess) {
            thermalStatusMonitor = monitor
        }
    }

    private fun unregisterThermalStatusListener() {
        val monitor = thermalStatusMonitor ?: return
        runCatching { monitor.unregister() }
        thermalStatusMonitor = null
    }

    private fun readCurrentThermalStatus(): Int {
        if (Build.VERSION.SDK_INT < Build.VERSION_CODES.Q) return -1
        val powerManager = getSystemService(POWER_SERVICE) as? PowerManager ?: return -1
        return runCatching { powerManager.getCurrentThermalStatus() }.getOrDefault(-1)
    }

    private fun refreshPerformanceProfileFromPreferences(thermalStatusOverride: Int? = null) {
        val savedPreset = getSharedPreferences(PERFORMANCE_PREFS, MODE_PRIVATE)
            .getInt(PERFORMANCE_PRESET_KEY, PRESET_AUTOMATIC)
            .coerceIn(PRESET_AUTOMATIC, PRESET_BATTERY_SAVER)
        applyPerformanceProfile(savedPreset, thermalStatusOverride)
    }

    private fun sustainedPerformanceModeSupport(powerManager: PowerManager?): Int {
        if (sustainedPerformanceSupportCode != Int.MIN_VALUE) {
            return sustainedPerformanceSupportCode
        }
        sustainedPerformanceSupportCode = if (powerManager == null) {
            -1
        } else {
            runCatching {
                if (powerManager.isSustainedPerformanceModeSupported()) 1 else 0
            }.getOrDefault(-1)
        }
        return sustainedPerformanceSupportCode
    }

    @android.annotation.TargetApi(Build.VERSION_CODES.Q)
    private class Api29ThermalMonitor(
        private val powerManager: PowerManager,
        onThermalStatusChanged: (Int) -> Unit
    ) {
        private val listener = PowerManager.OnThermalStatusChangedListener(onThermalStatusChanged)

        fun register() {
            powerManager.addThermalStatusListener(listener)
        }

        fun unregister() {
            powerManager.removeThermalStatusListener(listener)
        }
    }

    private fun createDashboard(
        engineInfo: String,
        engineStatus: String,
        hostCpuInfo: String,
        hostCpuTopology: String
    ): View {
        val page = LinearLayout(this).apply {
            orientation = LinearLayout.VERTICAL
            gravity = Gravity.CENTER_VERTICAL
            setPadding(dp(28), dp(20), dp(28), dp(20))
            setBackgroundColor(Color.rgb(7, 17, 31))
        }

        val scroll = ScrollView(this).apply {
            isFillViewport = true
            addView(page)
        }

        page.addView(label("AOT FREEDOM", 30f, Color.WHITE, true))
        page.addView(label("SINGLE-GAME PS VITA EMULATOR PROJECT", 11f, Color.rgb(115, 205, 239), true).apply {
            letterSpacing = 0.12f
            setPadding(0, dp(5), 0, dp(17))
        })

        val summary = panel()
        summary.addView(label("NATIVE ENGINE", 12f, Color.rgb(115, 205, 239), true))
        summary.addView(label(engineInfo, 17f, Color.WHITE, true).apply {
            setPadding(0, dp(8), 0, dp(4))
        })
        summary.addView(label(engineStatus, 13f, Color.rgb(190, 205, 221), false))
        page.addView(summary, matchWidth())

        val hostCpuPanel = panel()
        hostCpuPanel.addView(label("STAGE 3A — HOST CPU CAPABILITIES", 11f, Color.rgb(115, 205, 239), true))
        hostCpuPanel.addView(label(hostCpuInfo, 12.5f, Color.WHITE, false).apply {
            setPadding(0, dp(7), 0, 0)
        })
        hostCpuPanel.addView(label(
            "Runtime ISA detection only. The A32 guest CPU is only partially implemented; the Mali GPU renderer is a separate upcoming stage.",
            11f,
            Color.rgb(160, 180, 200),
            false
        ).apply {
            setPadding(0, dp(7), 0, 0)
        })
        page.addView(hostCpuPanel, matchWidth().apply { topMargin = dp(10) })

        val topologyPanel = panel()
        topologyPanel.addView(label("STAGE 3D — CPU TOPOLOGY", 11f, Color.rgb(115, 205, 239), true))
        topologyPanel.addView(label(hostCpuTopology, 12.5f, Color.WHITE, false).apply {
            setPadding(0, dp(7), 0, 0)
        })
        topologyPanel.addView(label(
            "Reads kernel-reported per-core capacity and cluster IDs when exposed. This does not identify an exact CPU model or change CPU affinity.",
            11f,
            Color.rgb(160, 180, 200),
            false
        ).apply { setPadding(0, dp(7), 0, 0) })
        page.addView(topologyPanel, matchWidth().apply { topMargin = dp(10) })

        val performancePanel = panel()
        performancePanel.addView(label(
            "STAGE 3C–3D — ADAPTIVE PERFORMANCE PROFILE",
            11f,
            Color.rgb(115, 205, 239),
            true
        ))
        performancePanel.addView(label(
            "Choose a conservative profile using RAM, power, thermal state, and kernel-reported CPU capacity when available.",
            12.5f,
            Color.WHITE,
            false
        ).apply { setPadding(0, dp(6), 0, dp(6)) })
        performancePanel.addView(label(
            "LIVE MONITOR: the profile refreshes when Android reports a thermal-status or Battery Saver change. Thermal exposure is tracked only while this screen is in the foreground.",
            11f,
            Color.rgb(160, 180, 200),
            false
        ).apply { setPadding(0, dp(4), 0, dp(8)) })

        val presetLabels = arrayOf(
            "Automatic",
            "Compatibility",
            "Balanced",
            "Performance",
            "Battery Saver"
        )
        performancePresetSpinner = Spinner(this).apply {
            adapter = ArrayAdapter(
                this@MainActivity,
                android.R.layout.simple_spinner_item,
                presetLabels
            ).also { it.setDropDownViewResource(android.R.layout.simple_spinner_dropdown_item) }
            val saved = getSharedPreferences(PERFORMANCE_PREFS, MODE_PRIVATE)
                .getInt(PERFORMANCE_PRESET_KEY, PRESET_AUTOMATIC)
                .coerceIn(PRESET_AUTOMATIC, PRESET_BATTERY_SAVER)
            setSelection(saved)
        }
        performancePanel.addView(performancePresetSpinner, matchWidth())

        val applyProfileButton = Button(this).apply {
            text = "APPLY PERFORMANCE PROFILE"
            isAllCaps = false
            setOnClickListener {
                val selectedPreset = performancePresetSpinner.selectedItemPosition
                    .coerceIn(PRESET_AUTOMATIC, PRESET_BATTERY_SAVER)
                getSharedPreferences(PERFORMANCE_PREFS, MODE_PRIVATE)
                    .edit()
                    .putInt(PERFORMANCE_PRESET_KEY, selectedPreset)
                    .apply()
                applyPerformanceProfile(selectedPreset)
            }
        }
        performancePanel.addView(applyProfileButton, matchWidth())

        performanceProfileView = label(
            "Reading device capability and system state…",
            12f,
            Color.rgb(190, 205, 221),
            false
        ).apply { setPadding(0, dp(10), 0, 0) }
        performancePanel.addView(performanceProfileView, matchWidth())
        performancePanel.addView(label(
            "This is a configuration preview. Rendering, frame pacing, texture cache, and parallel workers are not connected to the emulator yet.",
            11f,
            Color.rgb(255, 203, 119),
            false
        ).apply { setPadding(0, dp(8), 0, 0) })
        page.addView(performancePanel, matchWidth().apply { topMargin = dp(10) })

        val gameLibraryPanel = panel().apply {
            setPadding(dp(18), dp(16), dp(18), dp(16))
        }
        gameLibraryPanel.addView(label(
            "GAME LIBRARY — TESTABLE FOLDER",
            11f,
            Color.rgb(115, 205, 239),
            true
        ))
        gameLibraryPanel.addView(label(
            "Pilih folder game yang sudah diekstrak. Aplikasi akan mengingat aksesnya dan memeriksa ulang saat dibuka.",
            13f,
            Color.WHITE,
            false
        ).apply { setPadding(0, dp(7), 0, dp(7)) })

        gameFolderStatusView = label(
            "Belum ada folder game yang disimpan.",
            12.5f,
            Color.rgb(190, 205, 221),
            false
        ).apply { setPadding(0, dp(4), 0, dp(8)) }
        gameLibraryPanel.addView(gameFolderStatusView, matchWidth())

        val selectGameFolderButton = Button(this).apply {
            text = "ADD / CHANGE GAME FOLDER"
            isAllCaps = false
            setOnClickListener { openGameFolderPicker() }
        }
        gameLibraryPanel.addView(selectGameFolderButton, matchWidth())

        val gameActions = LinearLayout(this).apply {
            orientation = LinearLayout.HORIZONTAL
            gravity = Gravity.CENTER_VERTICAL
        }
        recheckSavedGameButton = Button(this).apply {
            text = "RECHECK"
            isAllCaps = false
            isEnabled = false
            setOnClickListener {
                val uri = savedGameTreeUri
                if (uri != null) inspectSelectedFolder(uri)
            }
        }
        gameActions.addView(recheckSavedGameButton, LinearLayout.LayoutParams(0, dp(48), 1f))

        removeSavedGameButton = Button(this).apply {
            text = "REMOVE"
            isAllCaps = false
            isEnabled = false
            setOnClickListener { removeSavedGameFolder() }
        }
        gameActions.addView(
            removeSavedGameButton,
            LinearLayout.LayoutParams(0, dp(48), 1f).apply { leftMargin = dp(8) }
        )
        gameLibraryPanel.addView(gameActions, matchWidth())

        inspectionResultView = label(
            "No game folder inspected yet.",
            13f,
            Color.rgb(190, 205, 221),
            false
        ).apply { setPadding(0, dp(10), 0, dp(6)) }
        gameLibraryPanel.addView(inspectionResultView, matchWidth())

        shareInspectionButton = Button(this).apply {
            text = "SHARE TEST REPORT"
            isAllCaps = false
            isEnabled = false
            setOnClickListener { shareDiagnosticReport() }
        }
        gameLibraryPanel.addView(shareInspectionButton, matchWidth())
        gameLibraryPanel.addView(label(
            "Folder checking only: eboot.bin and sce_sys/param.sfo are inspected. No game code is executed yet. VPK/PKG import is not available.",
            11f,
            Color.rgb(255, 203, 119),
            false
        ).apply { setPadding(0, dp(8), 0, 0) })
        page.addView(gameLibraryPanel, matchWidth().apply { topMargin = dp(12) })

        page.addView(label(
            "Android may block selecting certain storage roots. Choose the actual extracted game folder containing eboot.bin and sce_sys/param.sfo.",
            10.5f,
            Color.rgb(120, 139, 160),
            false
        ).apply { setPadding(dp(4), dp(8), dp(4), dp(4)) })

        return scroll
    }

    private fun applyPerformanceProfile(
        requestedPreset: Int,
        thermalStatusOverride: Int? = null
    ) {
        performanceProfileView.text = "Checking available RAM and Android power/thermal state…"

        val report = runCatching {
            val activityManager = getSystemService(ACTIVITY_SERVICE) as? ActivityManager
            val memoryInfo = ActivityManager.MemoryInfo()
            if (activityManager != null) {
                activityManager.getMemoryInfo(memoryInfo)
            }

            val powerManager = getSystemService(POWER_SERVICE) as? PowerManager
            val totalMemory = if (activityManager != null) memoryInfo.totalMem.coerceAtLeast(0L) else 0L
            val availableMemory = if (activityManager != null) memoryInfo.availMem.coerceAtLeast(0L) else 0L
            val lowRamDevice = activityManager?.isLowRamDevice() ?: true
            val systemLowMemory = if (activityManager != null) memoryInfo.lowMemory else true
            val powerSaveMode = powerManager?.isPowerSaveMode() ?: false
            val thermalStatus = thermalStatusOverride ?: readCurrentThermalStatus()
            val sustainedSupport = sustainedPerformanceModeSupport(powerManager)

            val profileReport = NativeBridge.nativeBuildPerformanceProfile(
                requestedPreset,
                totalMemory,
                availableMemory,
                lowRamDevice,
                systemLowMemory,
                powerSaveMode,
                thermalStatus,
                sustainedSupport
            )
            val thermalSessionReport = NativeBridge.nativeUpdateThermalSession(
                thermalStatus,
                SystemClock.elapsedRealtime()
            )
            "$profileReport\n\n$thermalSessionReport"
        }.getOrElse { error ->
            "Performance profile unavailable. Use Compatibility settings.\n${error.message ?: error.javaClass.simpleName}"
        }
        performanceProfileView.text = report
    }

    private fun openGameFolderPicker() {
        val intent = Intent(Intent.ACTION_OPEN_DOCUMENT_TREE).apply {
            addFlags(Intent.FLAG_GRANT_READ_URI_PERMISSION or Intent.FLAG_GRANT_PERSISTABLE_URI_PERMISSION)
            savedGameTreeUri?.let { savedUri ->
                putExtra(DocumentsContract.EXTRA_INITIAL_URI, savedUri)
            }
        }
        startActivityForResult(intent, REQUEST_GAME_FOLDER)
    }

    @Deprecated("Uses the platform Storage Access Framework folder picker for broad Android compatibility.")
    override fun onActivityResult(requestCode: Int, resultCode: Int, data: Intent?) {
        super.onActivityResult(requestCode, resultCode, data)
        if (requestCode != REQUEST_GAME_FOLDER || resultCode != RESULT_OK) return

        val resultIntent = data ?: return
        val treeUri = resultIntent.data ?: return
        val readFlags = resultIntent.flags and Intent.FLAG_GRANT_READ_URI_PERMISSION
        if (readFlags == 0) {
            gameFolderStatusView.text = "Folder tidak disimpan: Android tidak memberikan izin baca."
            Toast.makeText(this, "Izin baca folder tidak tersedia.", Toast.LENGTH_LONG).show()
            return
        }

        try {
            contentResolver.takePersistableUriPermission(treeUri, readFlags)
        } catch (error: Exception) {
            val reason = error.message ?: error.javaClass.simpleName
            gameFolderStatusView.text =
                "Izin folder tidak dapat disimpan. Coba pilih lokasi melalui Documents provider lain.\n$reason"
            Toast.makeText(this, "Akses folder tidak dapat disimpan.", Toast.LENGTH_LONG).show()
            return
        }

        val previousUri = savedGameTreeUri
        savedGameTreeUri = treeUri
        getSharedPreferences(GAME_LIBRARY_PREFS, MODE_PRIVATE)
            .edit()
            .putString(SAVED_GAME_TREE_URI_KEY, treeUri.toString())
            .apply()
        updateGameLibraryControls()

        if (previousUri != null && previousUri != treeUri) {
            releaseSavedReadPermission(previousUri)
        }
        inspectSelectedFolder(treeUri)
    }

    private fun restoreSavedGameFolder() {
        val savedValue = getSharedPreferences(GAME_LIBRARY_PREFS, MODE_PRIVATE)
            .getString(SAVED_GAME_TREE_URI_KEY, null)
        if (savedValue.isNullOrBlank()) {
            savedGameTreeUri = null
            gameFolderStatusView.text = "Belum ada folder game yang disimpan. Pilih folder hasil ekstraksi terlebih dahulu."
            inspectionResultView.text = "No game folder inspected yet."
            lastGameInspectionReport = ""
            updateGameLibraryControls()
            return
        }

        val savedUri = runCatching { Uri.parse(savedValue) }.getOrNull()
        if (savedUri == null) {
            clearSavedGameUriPreference()
            savedGameTreeUri = null
            gameFolderStatusView.text = "Lokasi folder tersimpan rusak. Silakan pilih folder game kembali."
            updateGameLibraryControls()
            return
        }

        val hasPersistedReadPermission = contentResolver.persistedUriPermissions.any { permission ->
            permission.uri == savedUri && permission.isReadPermission
        }
        if (!hasPersistedReadPermission) {
            clearSavedGameUriPreference()
            savedGameTreeUri = null
            gameFolderStatusView.text =
                "Izin folder sebelumnya sudah tidak tersedia. Pilih ulang folder game untuk memberi akses."
            inspectionResultView.text = "Folder lama tidak dapat dibuka karena izin baca sudah tidak tersimpan."
            lastGameInspectionReport = inspectionResultView.text.toString()
            updateGameLibraryControls()
            return
        }

        savedGameTreeUri = savedUri
        updateGameLibraryControls()
        inspectSelectedFolder(savedUri)
    }

    private fun inspectSelectedFolder(treeUri: Uri) {
        val folderName = readFolderDisplayName(treeUri)
        gameFolderStatusView.text = "Folder tersimpan: $folderName\nSedang memeriksa PARAM.SFO dan eboot.bin…"
        inspectionResultView.text = "Inspecting game metadata…"

        try {
            val rootDocumentId = DocumentsContract.getTreeDocumentId(treeUri)
            val sceSys = findChild(treeUri, rootDocumentId, "sce_sys")
                ?: throw IOException("Folder does not contain sce_sys/.")
            if (sceSys.mimeType != DocumentsContract.Document.MIME_TYPE_DIR) {
                throw IOException("sce_sys is not a directory.")
            }

            val paramSfo = findChild(treeUri, sceSys.documentId, "param.sfo")
                ?: throw IOException("Folder does not contain sce_sys/param.sfo.")
            val eboot = findChild(treeUri, rootDocumentId, "eboot.bin")
                ?: throw IOException("Folder does not contain eboot.bin.")
            if (paramSfo.mimeType == DocumentsContract.Document.MIME_TYPE_DIR ||
                eboot.mimeType == DocumentsContract.Document.MIME_TYPE_DIR) {
                throw IOException("param.sfo and eboot.bin must be files, not folders.")
            }

            val sfoUri = DocumentsContract.buildDocumentUriUsingTree(treeUri, paramSfo.documentId)
            val ebootUri = DocumentsContract.buildDocumentUriUsingTree(treeUri, eboot.documentId)
            val sfoBytes = readBoundedFile(sfoUri, MAX_SFO_BYTES)
            val ebootHeader = readFilePrefix(ebootUri, EBOOT_HEADER_BYTES)

            val report = NativeBridge.nativeInspectGameFiles(sfoBytes, ebootHeader)
            lastGameInspectionReport = report
            inspectionResultView.text = report
            gameFolderStatusView.text = if (report.startsWith("AOT GAME CONTENT VALIDATED")) {
                "Folder tersimpan: $folderName\nStatus: metadata A.O.T. dan header executable cocok."
            } else {
                "Folder tersimpan: $folderName\nStatus: pemeriksaan gagal. Lihat detail di bawah; folder tetap disimpan agar bisa diuji ulang."
            }
        } catch (error: Exception) {
            val reason = error.message ?: error.javaClass.simpleName
            lastGameInspectionReport = "GAME INSPECTION FAILED\n$reason"
            inspectionResultView.text = lastGameInspectionReport
            gameFolderStatusView.text =
                "Folder tersimpan: $folderName\nAkses folder gagal. Folder mungkin dipindahkan, dihapus, dilepas, atau provider sedang tidak tersedia."
            Toast.makeText(this, reason, Toast.LENGTH_LONG).show()
        }
        updateGameLibraryControls()
    }

    private fun readFolderDisplayName(treeUri: Uri): String {
        return runCatching {
            val rootDocumentId = DocumentsContract.getTreeDocumentId(treeUri)
            val rootDocumentUri = DocumentsContract.buildDocumentUriUsingTree(treeUri, rootDocumentId)
            contentResolver.query(
                rootDocumentUri,
                arrayOf(DocumentsContract.Document.COLUMN_DISPLAY_NAME),
                null,
                null,
                null
            )?.use { cursor ->
                if (cursor.moveToFirst()) {
                    cursor.getString(0)?.takeIf { it.isNotBlank() }
                } else {
                    null
                }
            }
        }.getOrNull() ?: "Folder game"
    }

    private fun updateGameLibraryControls() {
        val hasSavedFolder = savedGameTreeUri != null
        recheckSavedGameButton.isEnabled = hasSavedFolder
        removeSavedGameButton.isEnabled = hasSavedFolder
        shareInspectionButton.isEnabled = lastGameInspectionReport.isNotBlank()
    }

    private fun removeSavedGameFolder() {
        val oldUri = savedGameTreeUri
        clearSavedGameUriPreference()
        savedGameTreeUri = null
        lastGameInspectionReport = ""
        gameFolderStatusView.text = "Folder game dihapus dari pustaka aplikasi."
        inspectionResultView.text = "Pilihan folder dihapus. File game asli di penyimpanan tidak ikut dihapus."
        updateGameLibraryControls()
        if (oldUri != null) releaseSavedReadPermission(oldUri)
    }

    private fun clearSavedGameUriPreference() {
        getSharedPreferences(GAME_LIBRARY_PREFS, MODE_PRIVATE)
            .edit()
            .remove(SAVED_GAME_TREE_URI_KEY)
            .apply()
    }

    private fun releaseSavedReadPermission(uri: Uri) {
        runCatching {
            contentResolver.releasePersistableUriPermission(
                uri,
                Intent.FLAG_GRANT_READ_URI_PERMISSION
            )
        }
    }

    private fun shareDiagnosticReport() {
        if (lastGameInspectionReport.isBlank()) return
        val report = buildString {
            appendLine("AOT Freedom — Test Report")
            appendLine("App version: ${BuildConfig.VERSION_NAME}")
            appendLine("Device: ${Build.MANUFACTURER} ${Build.MODEL}")
            appendLine("Android: ${Build.VERSION.RELEASE} (API ${Build.VERSION.SDK_INT})")
            appendLine("Saved game folder: ${if (savedGameTreeUri != null) "yes" else "no"}")
            appendLine()
            appendLine("GAME INSPECTION")
            appendLine(lastGameInspectionReport)
            appendLine()
            appendLine("DEVICE PERFORMANCE PROFILE")
            appendLine(performanceProfileView.text.toString())
        }

        val sendIntent = Intent(Intent.ACTION_SEND).apply {
            type = "text/plain"
            putExtra(Intent.EXTRA_SUBJECT, "AOT Freedom test report")
            putExtra(Intent.EXTRA_TEXT, report)
        }
        runCatching {
            startActivity(Intent.createChooser(sendIntent, "Share AOT Freedom test report"))
        }.onFailure {
            Toast.makeText(this, "Tidak ada aplikasi untuk membagikan laporan.", Toast.LENGTH_LONG).show()
        }
    }

    private fun findChild(treeUri: Uri, parentDocumentId: String, targetName: String): ChildDocument? {
        val childrenUri = DocumentsContract.buildChildDocumentsUriUsingTree(treeUri, parentDocumentId)
        val projection = arrayOf(
            DocumentsContract.Document.COLUMN_DOCUMENT_ID,
            DocumentsContract.Document.COLUMN_DISPLAY_NAME,
            DocumentsContract.Document.COLUMN_MIME_TYPE
        )

        contentResolver.query(childrenUri, projection, null, null, null)?.use { cursor ->
            val idColumn = cursor.getColumnIndexOrThrow(DocumentsContract.Document.COLUMN_DOCUMENT_ID)
            val nameColumn = cursor.getColumnIndexOrThrow(DocumentsContract.Document.COLUMN_DISPLAY_NAME)
            val mimeColumn = cursor.getColumnIndexOrThrow(DocumentsContract.Document.COLUMN_MIME_TYPE)

            while (cursor.moveToNext()) {
                if (cursor.getString(nameColumn).equals(targetName, ignoreCase = true)) {
                    return ChildDocument(
                        documentId = cursor.getString(idColumn),
                        mimeType = cursor.getString(mimeColumn)
                    )
                }
            }
        } ?: throw IOException("Android file provider could not list the selected folder.")
        return null
    }

    private fun readBoundedFile(uri: Uri, maximumBytes: Int): ByteArray {
        val input = contentResolver.openInputStream(uri)
            ?: throw IOException("Could not open PARAM.SFO.")
        input.use { stream ->
            val output = ByteArrayOutputStream()
            val buffer = ByteArray(8 * 1024)
            while (true) {
                val count = stream.read(buffer)
                if (count < 0) break
                if (count == 0) continue
                if (output.size() > maximumBytes - count) {
                    throw IOException("PARAM.SFO exceeds the 1 MiB safety limit.")
                }
                output.write(buffer, 0, count)
            }
            if (output.size() < MIN_SFO_BYTES) {
                throw IOException("PARAM.SFO is incomplete.")
            }
            return output.toByteArray()
        }
    }

    private fun readFilePrefix(uri: Uri, maximumBytes: Int): ByteArray {
        val input = contentResolver.openInputStream(uri)
            ?: throw IOException("Could not open eboot.bin.")
        input.use { stream ->
            val output = ByteArrayOutputStream(maximumBytes)
            val buffer = ByteArray(maximumBytes)
            while (output.size() < maximumBytes) {
                val count = stream.read(buffer, 0, maximumBytes - output.size())
                if (count < 0) break
                if (count > 0) output.write(buffer, 0, count)
            }
            if (output.size() < 4) throw IOException("eboot.bin is too small to contain an executable header.")
            return output.toByteArray()
        }
    }

    private data class ChildDocument(val documentId: String, val mimeType: String)

    private fun panel(): LinearLayout = LinearLayout(this).apply {
        orientation = LinearLayout.VERTICAL
        setPadding(dp(18), dp(16), dp(18), dp(16))
        setBackgroundColor(Color.rgb(17, 34, 54))
    }

    private fun label(text: String, sizeSp: Float, color: Int, bold: Boolean): TextView = TextView(this).apply {
        this.text = text
        textSize = sizeSp
        setTextColor(color)
        if (bold) setTypeface(typeface, android.graphics.Typeface.BOLD)
    }

    private fun matchWidth(): LinearLayout.LayoutParams =
        LinearLayout.LayoutParams(LinearLayout.LayoutParams.MATCH_PARENT, LinearLayout.LayoutParams.WRAP_CONTENT)

    private fun dp(value: Int): Int = (value * resources.displayMetrics.density).toInt()

    companion object {
        private const val REQUEST_GAME_FOLDER = 4102
        private const val PERFORMANCE_PREFS = "aot_performance_preferences"
        private const val PERFORMANCE_PRESET_KEY = "selected_performance_preset"
        private const val GAME_LIBRARY_PREFS = "aot_game_library"
        private const val SAVED_GAME_TREE_URI_KEY = "saved_game_tree_uri"
        private const val PRESET_AUTOMATIC = 0
        private const val PRESET_BATTERY_SAVER = 4
        private const val MAX_SFO_BYTES = 1024 * 1024
        private const val MIN_SFO_BYTES = 20
        private const val EBOOT_HEADER_BYTES = 32
    }
}
