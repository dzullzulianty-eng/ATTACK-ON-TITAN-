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
    private lateinit var performancePresetSpinner: Spinner
    private lateinit var performanceProfileView: TextView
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

        val details = panel().apply {
            setPadding(dp(18), dp(14), dp(18), dp(14))
        }
        details.addView(label("STAGE 2 — GAME FILE INSPECTOR", 11f, Color.rgb(115, 205, 239), true))
        details.addView(label("Select the extracted PS Vita game folder. It must contain eboot.bin and sce_sys/param.sfo.", 14f, Color.WHITE, false).apply {
            setPadding(0, dp(7), 0, 0)
        })
        details.addView(label("VPK/PKG archive extraction and game execution are not implemented yet.", 12f, Color.rgb(255, 203, 119), false).apply {
            setPadding(0, dp(7), 0, 0)
        })
        val detailsParams = matchWidth().apply { topMargin = dp(12) }
        page.addView(details, detailsParams)

        val inspectButton = Button(this).apply {
            text = "SELECT EXTRACTED GAME FOLDER"
            isAllCaps = false
            setOnClickListener { openGameFolderPicker() }
        }
        val buttonParams = matchWidth().apply { topMargin = dp(14) }
        page.addView(inspectButton, buttonParams)

        inspectionResultView = label(
            "No game folder inspected yet.",
            13f,
            Color.rgb(190, 205, 221),
            false
        ).apply {
            setPadding(dp(4), dp(12), dp(4), dp(12))
        }
        page.addView(inspectionResultView, matchWidth())

        page.addView(label("File inspection only — no PS Vita code is executed.", 11f, Color.rgb(120, 139, 160), false).apply {
            gravity = Gravity.CENTER
            setPadding(0, dp(8), 0, 0)
        })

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
        }
        startActivityForResult(intent, REQUEST_GAME_FOLDER)
    }

    @Deprecated("Uses the platform Storage Access Framework folder picker for broad Android compatibility.")
    override fun onActivityResult(requestCode: Int, resultCode: Int, data: Intent?) {
        super.onActivityResult(requestCode, resultCode, data)
        if (requestCode != REQUEST_GAME_FOLDER || resultCode != RESULT_OK) return

        val resultIntent = data ?: return
        val treeUri = resultIntent.data ?: return
        val readPermission = resultIntent.flags and Intent.FLAG_GRANT_READ_URI_PERMISSION
        runCatching { contentResolver.takePersistableUriPermission(treeUri, readPermission) }
        inspectSelectedFolder(treeUri)
    }

    private fun inspectSelectedFolder(treeUri: Uri) {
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
            inspectionResultView.text = report
        } catch (error: Exception) {
            val reason = error.message ?: error.javaClass.simpleName
            inspectionResultView.text = "GAME INSPECTION FAILED\n$reason"
            Toast.makeText(this, reason, Toast.LENGTH_LONG).show()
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
        private const val PRESET_AUTOMATIC = 0
        private const val PRESET_BATTERY_SAVER = 4
        private const val MAX_SFO_BYTES = 1024 * 1024
        private const val MIN_SFO_BYTES = 20
        private const val EBOOT_HEADER_BYTES = 32
    }
}
