package com.dzullzulianty.aotfreedom

import android.app.Activity
import android.graphics.Color
import android.os.Bundle
import android.view.Gravity
import android.view.View
import android.widget.Button
import android.widget.LinearLayout
import android.widget.ScrollView
import android.widget.TextView
import android.widget.Toast

class MainActivity : Activity() {
    override fun onCreate(savedInstanceState: Bundle?) {
        super.onCreate(savedInstanceState)

        window.statusBarColor = Color.rgb(7, 17, 31)
        window.navigationBarColor = Color.rgb(7, 17, 31)

        val engineInfo = runCatching { NativeBridge.nativeGetEngineInfo() }
            .getOrElse { "Native engine could not be loaded" }
        val engineStatus = runCatching { NativeBridge.nativeGetEngineStatus() }
            .getOrElse { "JNI bridge unavailable" }

        setContentView(createDashboard(engineInfo, engineStatus))
    }

    private fun createDashboard(engineInfo: String, engineStatus: String): View {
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
        summary.addView(label("PROJECT FOUNDATION", 12f, Color.rgb(115, 205, 239), true))
        summary.addView(label(engineInfo, 17f, Color.WHITE, true).apply {
            setPadding(0, dp(8), 0, dp(4))
        })
        summary.addView(label(engineStatus, 13f, Color.rgb(190, 205, 221), false))
        page.addView(summary, matchWidth())

        val details = panel().apply {
            setPadding(dp(18), dp(14), dp(18), dp(14))
        }
        details.addView(label("CURRENT MILESTONE", 11f, Color.rgb(115, 205, 239), true))
        details.addView(label("Stage 1 / 10 — Android + C++ foundation", 15f, Color.WHITE, true).apply {
            setPadding(0, dp(7), 0, dp(3))
        })
        details.addView(label("Game execution: not implemented yet", 13f, Color.rgb(255, 203, 119), false))
        details.addView(label("No game, firmware, keys, or copyrighted assets are included.", 12f, Color.rgb(157, 174, 194), false).apply {
            setPadding(0, dp(5), 0, 0)
        })
        val detailsParams = matchWidth().apply { topMargin = dp(12) }
        page.addView(details, detailsParams)

        val checkButton = Button(this).apply {
            text = "CHECK NATIVE ENGINE"
            isAllCaps = false
            setOnClickListener {
                Toast.makeText(this@MainActivity, engineStatus, Toast.LENGTH_LONG).show()
            }
        }
        val buttonParams = matchWidth().apply { topMargin = dp(14) }
        page.addView(checkButton, buttonParams)

        page.addView(label("A new implementation. No Vita3K source is bundled.", 11f, Color.rgb(120, 139, 160), false).apply {
            gravity = Gravity.CENTER
            setPadding(0, dp(10), 0, 0)
        })

        return scroll
    }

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
}
