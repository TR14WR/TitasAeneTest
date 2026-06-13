package com.example.titasaene.ui.game

import android.content.Intent
import android.os.Bundle
import android.view.Gravity
import android.view.LayoutInflater
import android.view.View
import android.view.WindowManager
import android.widget.FrameLayout
import android.widget.LinearLayout
import android.widget.ScrollView
import android.widget.TextView
import androidx.core.view.ViewCompat
import androidx.core.view.WindowCompat
import androidx.core.view.WindowInsetsCompat
import androidx.core.view.WindowInsetsControllerCompat
import androidx.core.view.setPadding
import com.example.titasaene.R
import com.example.titasaene.core.AppSettings
import com.example.titasaene.core.NativeRes
import com.example.titasaene.data.DeathInfo
import com.example.titasaene.ui.glossary.GlossaryHexView
import com.example.titasaene.ui.glossary.GlossaryUi
import com.example.titasaene.ui.menu.MenuActivity
import com.example.titasaene.ui.tutorial.TutorialData
import com.google.androidgamesdk.GameActivity
import com.google.android.material.button.MaterialButton

class GameNativeActivity : GameActivity() {
    companion object {
        const val EXTRA_NEON_GRID = "extra_neon_grid"
        const val EXTRA_HAPTICS = "extra_haptics"
        const val EXTRA_FIELD_ANIMATIONS = "extra_field_animations"
        const val EXTRA_NEON_INTENSITY = "extra_neon_intensity"
        const val EXTRA_TUTORIAL_MODE = "extra_tutorial_mode"
        const val EXTRA_LIGHT_THEME = "extra_light_theme"

        init {
            System.loadLibrary("titasaene")
        }
    }

    private external fun nativeSetConfig(
        neonGrid: Boolean,
        haptics: Boolean,
        fieldAnimations: Boolean,
        neonIntensity: Float,
        tutorialMode: Boolean,
        lightTheme: Boolean
    )
    private external fun nativeSetStringIds(ids: IntArray)
    private external fun nativeOnInventorySlotTapped(slotIndex: Int)
    private external fun nativeOnPrayerSelected(prayerIndex: Int)
    private external fun nativeOnEndingChoiceSelected(choiceIndex: Int)
    private external fun nativeSetGameInputBlocked(blocked: Boolean)
    private external fun nativeGlossaryOverlay(open: Boolean)

    private lateinit var roomLabel: TextView
    private lateinit var deathOverlay: FrameLayout
    private lateinit var deathText: TextView
    private lateinit var deathKillerLabel: TextView
    private lateinit var deathKillerHex: GlossaryHexView
    private lateinit var deathKillerDesc: TextView
    private lateinit var prayerOverlay: FrameLayout
    private lateinit var endingOverlay: FrameLayout
    private lateinit var endingResultOverlay: FrameLayout
    private lateinit var endingResultText: TextView
    private lateinit var glossaryOverlay: FrameLayout
    private lateinit var glossaryContent: LinearLayout
    private lateinit var invRow: LinearLayout
    private val inventoryButtons = ArrayList<MaterialButton>()
    private lateinit var tutorialHintBar: LinearLayout
    private lateinit var tutorialHintText: TextView
    private lateinit var tutorialCompleteOverlay: FrameLayout
    private var tutorialMode = false

    override fun onCreate(savedInstanceState: Bundle?) {
        super.onCreate(savedInstanceState)
        WindowCompat.setDecorFitsSystemWindows(window, false)
        hide_system_bars()

        roomLabel = TextView(this).apply {
            text = ""
            setTextColor(getColor(R.color.neon_cyan))
            textSize = 16f
            setPadding(20)
            gravity = Gravity.CENTER
            setBackgroundColor(getColor(R.color.bg_chip))
        }
        addContentView(roomLabel, FrameLayout.LayoutParams(
            FrameLayout.LayoutParams.WRAP_CONTENT,
            FrameLayout.LayoutParams.WRAP_CONTENT
        ).apply {
            gravity = Gravity.TOP or Gravity.CENTER_HORIZONTAL
            topMargin = (16 * resources.displayMetrics.density).toInt()
        })

        deathText = TextView(this).apply {
            setTextColor(getColor(R.color.text_main))
            textSize = 18f
            gravity = Gravity.CENTER
        }
        deathKillerLabel = TextView(this).apply {
            setTextColor(getColor(R.color.neon_red))
            textSize = 16f
            gravity = Gravity.CENTER
            val density = resources.displayMetrics.density
            setPadding(0, (12 * density).toInt(), 0, 0)
        }
        deathKillerHex = GlossaryHexView(this).apply {
            val density = resources.displayMetrics.density
            layoutParams = LinearLayout.LayoutParams(
                (96 * density).toInt(),
                (96 * density).toInt()
            ).apply {
                gravity = Gravity.CENTER_HORIZONTAL
                topMargin = (8 * density).toInt()
            }
        }
        deathKillerDesc = TextView(this).apply {
            setTextColor(getColor(R.color.text_dim))
            textSize = 14f
            setLineSpacing(4f, 1f)
            gravity = Gravity.CENTER
            val density = resources.displayMetrics.density
            setPadding(0, (8 * density).toInt(), 0, 0)
        }
        val btnMenu = MaterialButton(this).apply {
            text = getString(R.string.menu_exit)
            setOnClickListener { finish() }
        }
        val deathCard = LinearLayout(this).apply {
            orientation = LinearLayout.VERTICAL
            gravity = Gravity.CENTER_HORIZONTAL
            setPadding((20 * resources.displayMetrics.density).toInt())
            setBackgroundColor(getColor(R.color.bg_panel))
            addView(deathText)
            addView(deathKillerLabel)
            addView(deathKillerHex)
            addView(deathKillerDesc)
            addView(btnMenu, LinearLayout.LayoutParams(
                LinearLayout.LayoutParams.MATCH_PARENT,
                LinearLayout.LayoutParams.WRAP_CONTENT
            ).apply { topMargin = (16 * resources.displayMetrics.density).toInt() })
        }
        deathOverlay = make_fullscreen_overlay(getColor(R.color.bg_scrim)).apply {
            addView(deathCard, FrameLayout.LayoutParams(
                FrameLayout.LayoutParams.MATCH_PARENT,
                FrameLayout.LayoutParams.WRAP_CONTENT,
                Gravity.CENTER
            ).apply {
                marginStart = (20 * resources.displayMetrics.density).toInt()
                marginEnd = (20 * resources.displayMetrics.density).toInt()
            })
        }

        val prayerCard = LinearLayout(this).apply {
            orientation = LinearLayout.VERTICAL
            gravity = Gravity.CENTER_HORIZONTAL
            setPadding((18 * resources.displayMetrics.density).toInt())
            setBackgroundColor(getColor(R.color.bg_panel))
        }
        prayerCard.addView(TextView(this).apply {
            text = getString(R.string.game_prayer_title)
            textSize = 18f
            setTextColor(getColor(R.color.neon_cyan))
            gravity = Gravity.CENTER
        })
        prayerCard.addView(TextView(this).apply {
            text = getString(R.string.game_prayer_prompt)
            setTextColor(getColor(R.color.text_main))
        })
        listOf(
            R.string.game_prayer_0,
            R.string.game_prayer_1,
            R.string.game_prayer_2
        ).forEachIndexed { idx, res ->
            prayerCard.addView(MaterialButton(this).apply {
                text = getString(res)
                setOnClickListener { nativeOnPrayerSelected(idx) }
            }, LinearLayout.LayoutParams(
                LinearLayout.LayoutParams.MATCH_PARENT,
                LinearLayout.LayoutParams.WRAP_CONTENT
            ).apply { topMargin = (8 * resources.displayMetrics.density).toInt() })
        }
        prayerOverlay = make_fullscreen_overlay(getColor(R.color.bg_scrim)).apply {
            addView(prayerCard, FrameLayout.LayoutParams(
                FrameLayout.LayoutParams.MATCH_PARENT,
                FrameLayout.LayoutParams.WRAP_CONTENT,
                Gravity.CENTER
            ).apply {
                marginStart = (14 * resources.displayMetrics.density).toInt()
                marginEnd = (14 * resources.displayMetrics.density).toInt()
            })
        }

        val endingCard = LinearLayout(this).apply {
            orientation = LinearLayout.VERTICAL
            gravity = Gravity.CENTER_HORIZONTAL
            setPadding((18 * resources.displayMetrics.density).toInt())
            setBackgroundColor(getColor(R.color.bg_panel))
        }
        endingCard.addView(TextView(this).apply {
            text = getString(R.string.ending_dogma_title)
            textSize = 18f
            setTextColor(getColor(R.color.neon_cyan))
            gravity = Gravity.CENTER
        })
        val loreScroll = ScrollView(this).apply {
            layoutParams = LinearLayout.LayoutParams(
                LinearLayout.LayoutParams.MATCH_PARENT,
                (220 * resources.displayMetrics.density).toInt()
            ).apply { topMargin = (12 * resources.displayMetrics.density).toInt() }
        }
        loreScroll.addView(TextView(this).apply {
            text = getString(R.string.true_the_war_what_killed_the_world)
            setTextColor(getColor(R.color.text_main))
            textSize = 14f
            setLineSpacing(4f, 1f)
        })
        endingCard.addView(loreScroll)
        listOf(
            R.string.ending_choice_spread_truth,
            R.string.ending_choice_guard_secret
        ).forEachIndexed { idx, res ->
            endingCard.addView(MaterialButton(this).apply {
                text = getString(res)
                setOnClickListener { nativeOnEndingChoiceSelected(idx) }
            }, LinearLayout.LayoutParams(
                LinearLayout.LayoutParams.MATCH_PARENT,
                LinearLayout.LayoutParams.WRAP_CONTENT
            ).apply { topMargin = (8 * resources.displayMetrics.density).toInt() })
        }
        endingOverlay = make_fullscreen_overlay(getColor(R.color.bg_scrim)).apply {
            addView(endingCard, FrameLayout.LayoutParams(
                FrameLayout.LayoutParams.MATCH_PARENT,
                FrameLayout.LayoutParams.WRAP_CONTENT,
                Gravity.CENTER
            ).apply {
                marginStart = (14 * resources.displayMetrics.density).toInt()
                marginEnd = (14 * resources.displayMetrics.density).toInt()
            })
        }

        endingResultText = TextView(this).apply {
            setTextColor(getColor(R.color.text_main))
            textSize = 16f
            setLineSpacing(4f, 1f)
            gravity = Gravity.CENTER
        }
        val endingResultCard = LinearLayout(this).apply {
            orientation = LinearLayout.VERTICAL
            gravity = Gravity.CENTER_HORIZONTAL
            setPadding((20 * resources.displayMetrics.density).toInt())
            setBackgroundColor(getColor(R.color.bg_panel))
            addView(TextView(this@GameNativeActivity).apply {
                text = getString(R.string.ending_dogma_title)
                textSize = 20f
                setTextColor(getColor(R.color.neon_green))
                gravity = Gravity.CENTER
            })
            addView(endingResultText, LinearLayout.LayoutParams(
                LinearLayout.LayoutParams.MATCH_PARENT,
                LinearLayout.LayoutParams.WRAP_CONTENT
            ).apply { topMargin = (12 * resources.displayMetrics.density).toInt() })
            addView(MaterialButton(this@GameNativeActivity).apply {
                text = getString(R.string.tutorial_to_menu)
                setOnClickListener {
                    startActivity(Intent(this@GameNativeActivity, MenuActivity::class.java))
                    finish()
                }
            }, LinearLayout.LayoutParams(
                LinearLayout.LayoutParams.MATCH_PARENT,
                LinearLayout.LayoutParams.WRAP_CONTENT
            ).apply { topMargin = (16 * resources.displayMetrics.density).toInt() })
        }
        endingResultOverlay = make_fullscreen_overlay(getColor(R.color.bg_scrim)).apply {
            addView(endingResultCard, FrameLayout.LayoutParams(
                FrameLayout.LayoutParams.MATCH_PARENT,
                FrameLayout.LayoutParams.WRAP_CONTENT,
                Gravity.CENTER
            ).apply {
                marginStart = (20 * resources.displayMetrics.density).toInt()
                marginEnd = (20 * resources.displayMetrics.density).toInt()
            })
            visibility = View.GONE
        }

        glossaryOverlay = make_fullscreen_overlay(getColor(R.color.bg_scrim)).apply {
            val inflated = LayoutInflater.from(this@GameNativeActivity)
                .inflate(R.layout.activity_glossary, this, false)
            glossaryContent = inflated.findViewById(R.id.glossary_content)
            inflated.findViewById<View>(R.id.btn_glossary_back).setOnClickListener { hide_glossary_overlay() }
            inflated.findViewById<View>(R.id.btn_tab_guide).setOnClickListener {
                GlossaryUi.showSection(this@GameNativeActivity, glossaryContent, GlossaryUi.Section.GUIDE)
            }
            inflated.findViewById<View>(R.id.btn_tab_tiles).setOnClickListener {
                GlossaryUi.showSection(this@GameNativeActivity, glossaryContent, GlossaryUi.Section.TILES)
            }
            inflated.findViewById<View>(R.id.btn_tab_enemies).setOnClickListener {
                GlossaryUi.showSection(this@GameNativeActivity, glossaryContent, GlossaryUi.Section.ENEMIES)
            }
            inflated.findViewById<View>(R.id.btn_tab_items).setOnClickListener {
                GlossaryUi.showSection(this@GameNativeActivity, glossaryContent, GlossaryUi.Section.ITEMS)
            }
            inflated.findViewById<View>(R.id.btn_tab_gods).setOnClickListener {
                GlossaryUi.showSection(this@GameNativeActivity, glossaryContent, GlossaryUi.Section.GODS)
            }
            GlossaryUi.showSection(this@GameNativeActivity, glossaryContent, GlossaryUi.Section.GUIDE)
            addView(inflated, FrameLayout.LayoutParams(
                FrameLayout.LayoutParams.MATCH_PARENT,
                FrameLayout.LayoutParams.MATCH_PARENT
            ))
            visibility = View.GONE
        }

        invRow = LinearLayout(this).apply {
            orientation = LinearLayout.HORIZONTAL
            gravity = Gravity.CENTER
            setPadding((10 * resources.displayMetrics.density).toInt())
            setBackgroundColor(getColor(R.color.bg_chip))
        }
        for (i in 0 until 5) {
            val b = MaterialButton(this).apply {
                text = ""
                minWidth = 0
                setOnClickListener { nativeOnInventorySlotTapped(i) }
            }
            inventoryButtons.add(b)
            invRow.addView(b, LinearLayout.LayoutParams(0, LinearLayout.LayoutParams.WRAP_CONTENT, 1f).apply {
                marginStart = (4 * resources.displayMetrics.density).toInt()
                marginEnd = (4 * resources.displayMetrics.density).toInt()
            })
        }
        val invLp = FrameLayout.LayoutParams(
            FrameLayout.LayoutParams.MATCH_PARENT,
            FrameLayout.LayoutParams.WRAP_CONTENT
        ).apply {
            gravity = Gravity.BOTTOM or Gravity.CENTER_HORIZONTAL
            bottomMargin = (20 * resources.displayMetrics.density).toInt()
            marginStart = (12 * resources.displayMetrics.density).toInt()
            marginEnd = (12 * resources.displayMetrics.density).toInt()
        }
        addContentView(invRow, invLp)

        tutorialHintText = TextView(this).apply {
            setTextColor(getColor(R.color.text_main))
            textSize = 14f
        }
        tutorialHintBar = LinearLayout(this).apply {
            orientation = LinearLayout.VERTICAL
            setPadding((14 * resources.displayMetrics.density).toInt())
            setBackgroundColor(getColor(R.color.bg_panel))
            addView(TextView(this@GameNativeActivity).apply {
                text = getString(R.string.tutorial_title)
                setTextColor(getColor(R.color.neon_green))
                textSize = 13f
            })
            addView(tutorialHintText)
            visibility = View.GONE
        }
        addContentView(tutorialHintBar, FrameLayout.LayoutParams(
            FrameLayout.LayoutParams.MATCH_PARENT,
            FrameLayout.LayoutParams.WRAP_CONTENT
        ).apply {
            gravity = Gravity.BOTTOM
            marginStart = (10 * resources.displayMetrics.density).toInt()
            marginEnd = (10 * resources.displayMetrics.density).toInt()
            bottomMargin = (88 * resources.displayMetrics.density).toInt()
        })

        val completeCard = LinearLayout(this).apply {
            orientation = LinearLayout.VERTICAL
            gravity = Gravity.CENTER_HORIZONTAL
            setPadding((20 * resources.displayMetrics.density).toInt())
            setBackgroundColor(getColor(R.color.bg_panel))
            addView(TextView(this@GameNativeActivity).apply {
                text = getString(R.string.tutorial_done_title)
                textSize = 20f
                setTextColor(getColor(R.color.neon_green))
                gravity = Gravity.CENTER
            })
            addView(TextView(this@GameNativeActivity).apply {
                text = getString(R.string.tutorial_done_body)
                setTextColor(getColor(R.color.text_main))
                textSize = 15f
                setPadding(0, (12 * resources.displayMetrics.density).toInt(), 0, 0)
            })
            addView(MaterialButton(this@GameNativeActivity).apply {
                text = getString(R.string.tutorial_play_full)
                setOnClickListener { open_full_game() }
            }, LinearLayout.LayoutParams(
                LinearLayout.LayoutParams.MATCH_PARENT,
                LinearLayout.LayoutParams.WRAP_CONTENT
            ).apply { topMargin = (16 * resources.displayMetrics.density).toInt() })
            addView(MaterialButton(this@GameNativeActivity).apply {
                text = getString(R.string.tutorial_to_menu)
                setOnClickListener {
                    startActivity(Intent(this@GameNativeActivity, MenuActivity::class.java))
                    finish()
                }
            }, LinearLayout.LayoutParams(
                LinearLayout.LayoutParams.MATCH_PARENT,
                LinearLayout.LayoutParams.WRAP_CONTENT
            ).apply { topMargin = (8 * resources.displayMetrics.density).toInt() })
        }
        tutorialCompleteOverlay = make_fullscreen_overlay(getColor(R.color.bg_scrim)).apply {
            addView(completeCard, FrameLayout.LayoutParams(
                FrameLayout.LayoutParams.MATCH_PARENT,
                FrameLayout.LayoutParams.WRAP_CONTENT,
                Gravity.CENTER
            ).apply {
                marginStart = (20 * resources.displayMetrics.density).toInt()
                marginEnd = (20 * resources.displayMetrics.density).toInt()
            })
            visibility = View.GONE
        }

        ViewCompat.setOnApplyWindowInsetsListener(invRow) { v, insets ->
            val bars = insets.getInsets(WindowInsetsCompat.Type.systemBars())
            v.setPadding(v.paddingLeft, v.paddingTop, v.paddingRight, (8 * resources.displayMetrics.density).toInt())
            val lp = v.layoutParams as FrameLayout.LayoutParams
            lp.bottomMargin = bars.bottom + (12 * resources.displayMetrics.density).toInt()
            v.layoutParams = lp
            insets
        }

        val btnToMenu = MaterialButton(this).apply {
            text = getString(R.string.game_to_menu)
            setOnClickListener {
                startActivity(Intent(this@GameNativeActivity, MenuActivity::class.java))
            }
        }
        addContentView(btnToMenu, FrameLayout.LayoutParams(
            FrameLayout.LayoutParams.WRAP_CONTENT,
            FrameLayout.LayoutParams.WRAP_CONTENT
        ).apply {
            gravity = Gravity.TOP or Gravity.START
            topMargin = (16 * resources.displayMetrics.density).toInt()
            marginStart = (12 * resources.displayMetrics.density).toInt()
        })

        val btnGlossary = MaterialButton(this).apply {
            text = getString(R.string.game_glossary)
            minWidth = 0
            minimumWidth = 0
            setOnClickListener { show_glossary_overlay() }
        }
        addContentView(btnGlossary, FrameLayout.LayoutParams(
            FrameLayout.LayoutParams.WRAP_CONTENT,
            FrameLayout.LayoutParams.WRAP_CONTENT
        ).apply {
            gravity = Gravity.TOP or Gravity.END
            topMargin = (16 * resources.displayMetrics.density).toInt()
            marginEnd = (12 * resources.displayMetrics.density).toInt()
        })

        // РћРІРµСЂР»РµРё РїРѕРІРµСЂС… РІСЃРµРіРѕ вЂ” РїРµСЂРµС…РІР°С‚С‹РІР°СЋС‚ РєР°СЃР°РЅРёСЏ
        addContentView(deathOverlay, fullscreen_lp())
        addContentView(prayerOverlay, fullscreen_lp())
        addContentView(endingOverlay, fullscreen_lp())
        addContentView(endingResultOverlay, fullscreen_lp())
        addContentView(glossaryOverlay, fullscreen_lp())
        addContentView(tutorialCompleteOverlay, fullscreen_lp())

        tutorialMode = intent.getBooleanExtra(EXTRA_TUTORIAL_MODE, false)
        val neonGrid = intent.getBooleanExtra(EXTRA_NEON_GRID, true)
        val haptics = intent.getBooleanExtra(EXTRA_HAPTICS, true)
        val fieldAnimations = intent.getBooleanExtra(EXTRA_FIELD_ANIMATIONS, true)
        val neonIntensity = intent.getFloatExtra(EXTRA_NEON_INTENSITY, 1.0f)
        val lightTheme = intent.getBooleanExtra(EXTRA_LIGHT_THEME, false)
        nativeSetConfig(neonGrid, haptics, fieldAnimations, neonIntensity, tutorialMode, lightTheme)
        nativeSetStringIds(NativeRes.stringIds)
        if (tutorialMode) {
            tutorialHintBar.visibility = View.VISIBLE
            update_tutorial_hint(0)
        }
        update_input_block()
    }

    private fun open_full_game() {
        startActivity(Intent(this, GameNativeActivity::class.java).apply {
            AppSettings.fillGameIntent(this@GameNativeActivity, this)
        })
        finish()
    }

    private fun update_tutorial_hint(phase: Int) {
        if (!tutorialMode) return
        val res = TutorialData.practiceHintRes(phase)
        tutorialHintText.text = if (phase == 3) {
            getString(res, getString(R.string.inv_grenade))
        } else {
            getString(res)
        }
    }

    @Suppress("unused")
    fun onTutorialPhaseChanged(phase: Int) {
        runOnUiThread { update_tutorial_hint(phase) }
    }

    @Suppress("unused")
    fun onTutorialFinished() {
        runOnUiThread {
            tutorialHintBar.visibility = View.GONE
            tutorialCompleteOverlay.visibility = View.VISIBLE
            tutorialCompleteOverlay.bringToFront()
            update_input_block()
        }
    }

    private fun make_fullscreen_overlay(bg: Int): FrameLayout {
        return FrameLayout(this).apply {
            setBackgroundColor(bg)
            visibility = View.GONE
            isClickable = true
            isFocusable = true
            elevation = 24f
            setOnTouchListener { _, _ -> true }
        }
    }

    private fun fullscreen_lp() = FrameLayout.LayoutParams(
        FrameLayout.LayoutParams.MATCH_PARENT,
        FrameLayout.LayoutParams.MATCH_PARENT
    )

    private fun show_glossary_overlay() {
        glossaryOverlay.visibility = View.VISIBLE
        glossaryOverlay.bringToFront()
        update_input_block()
    }

    private fun hide_glossary_overlay() {
        glossaryOverlay.visibility = View.GONE
        update_input_block()
    }

    private fun update_input_block() {
        val block = prayerOverlay.visibility == View.VISIBLE
                || endingOverlay.visibility == View.VISIBLE
                || endingResultOverlay.visibility == View.VISIBLE
                || deathOverlay.visibility == View.VISIBLE
                || glossaryOverlay.visibility == View.VISIBLE
                || tutorialCompleteOverlay.visibility == View.VISIBLE
        nativeSetGameInputBlocked(block)
        nativeGlossaryOverlay(glossaryOverlay.visibility == View.VISIBLE)
    }

    fun setRoomName(name: String) {
        runOnUiThread { roomLabel.text = name }
    }

    fun showDeathScreen(roomsCleared: Int, killerType: Int) {
        runOnUiThread {
            val info = DeathInfo.from(killerType)
            deathText.text = getString(R.string.death_rooms, roomsCleared)
            deathKillerLabel.text = getString(R.string.death_killer_label, getString(info.nameRes))
            deathKillerDesc.text = getString(info.descRes)
            if (info.hexKind != null) {
                deathKillerHex.visibility = View.VISIBLE
                deathKillerHex.kind = info.hexKind
            } else {
                deathKillerHex.visibility = View.GONE
            }
            deathOverlay.visibility = View.VISIBLE
            deathOverlay.bringToFront()
            update_input_block()
        }
    }

    fun hideDeathScreen() {
        runOnUiThread {
            deathOverlay.visibility = View.GONE
            update_input_block()
        }
    }

    fun setInventorySlot(index: Int, text: String) {
        runOnUiThread {
            if (index in inventoryButtons.indices) {
                inventoryButtons[index].text = text
                inventoryButtons[index].isEnabled = text.isNotEmpty()
            }
        }
    }

    fun showPrayerOverlay() {
        runOnUiThread {
            prayerOverlay.visibility = View.VISIBLE
            prayerOverlay.bringToFront()
            update_input_block()
        }
    }

    fun hidePrayerOverlay() {
        runOnUiThread {
            prayerOverlay.visibility = View.GONE
            update_input_block()
        }
    }

    fun showEndingOverlay() {
        runOnUiThread {
            endingOverlay.visibility = View.VISIBLE
            endingOverlay.bringToFront()
            update_input_block()
        }
    }

    fun hideEndingOverlay() {
        runOnUiThread {
            endingOverlay.visibility = View.GONE
            update_input_block()
        }
    }

    fun showEndingResult(choice: Int) {
        runOnUiThread {
            endingOverlay.visibility = View.GONE
            val textRes = if (choice == 0) {
                R.string.ending_result_spread_truth
            } else {
                R.string.ending_result_guard_secret
            }
            endingResultText.text = getString(textRes)
            endingResultOverlay.visibility = View.VISIBLE
            endingResultOverlay.bringToFront()
            update_input_block()
        }
    }

    override fun onWindowFocusChanged(hasFocus: Boolean) {
        super.onWindowFocusChanged(hasFocus)
        if (hasFocus) hide_system_bars()
    }

    override fun onResume() {
        super.onResume()
        hide_system_bars()
        update_input_block()
    }

    private fun hide_system_bars() {
        window.addFlags(WindowManager.LayoutParams.FLAG_FULLSCREEN)
        val controller = WindowInsetsControllerCompat(window, window.decorView)
        controller.hide(WindowInsetsCompat.Type.systemBars())
        controller.systemBarsBehavior =
            WindowInsetsControllerCompat.BEHAVIOR_SHOW_TRANSIENT_BARS_BY_SWIPE
    }
}
