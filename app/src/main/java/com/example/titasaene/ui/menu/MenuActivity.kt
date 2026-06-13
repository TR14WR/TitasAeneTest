package com.example.titasaene.ui.menu

import android.content.Intent
import android.os.Bundle
import androidx.appcompat.app.AppCompatActivity
import androidx.core.content.edit
import com.example.titasaene.R
import com.example.titasaene.core.AppLocale
import com.example.titasaene.core.AppSettings
import com.example.titasaene.ui.achievements.AchievementsActivity
import com.example.titasaene.ui.game.GameNativeActivity
import com.example.titasaene.ui.glossary.GlossaryActivity
import com.example.titasaene.ui.settings.SettingsActivity
import com.example.titasaene.ui.tutorial.TutorialActivity

class MenuActivity : AppCompatActivity() {
    override fun onCreate(savedInstanceState: Bundle?) {
        super.onCreate(savedInstanceState)
        setContentView(R.layout.activity_menu)
        initDefaults()

        findViewById<android.view.View>(R.id.btnStart).setOnClickListener {
            startActivity(Intent(this, GameNativeActivity::class.java).apply {
                AppSettings.fillGameIntent(this@MenuActivity, this)
            })
        }
        findViewById<android.view.View>(R.id.btnSettings).setOnClickListener {
            startActivity(Intent(this, SettingsActivity::class.java))
        }
        findViewById<android.view.View>(R.id.btnAchievements).setOnClickListener {
            startActivity(Intent(this, AchievementsActivity::class.java))
        }
        findViewById<android.view.View>(R.id.btnGlossary).setOnClickListener {
            startActivity(Intent(this, GlossaryActivity::class.java))
        }
        findViewById<android.view.View>(R.id.btnTutorial).setOnClickListener {
            startActivity(Intent(this, TutorialActivity::class.java))
        }
        findViewById<android.view.View>(R.id.btnExit).setOnClickListener { finishAffinity() }
    }

    private fun initDefaults() {
        val p = AppSettings.prefs(this)
        if (p.contains(AppSettings.KEY_NEON_GRID)) return
        p.edit {
            putBoolean(AppSettings.KEY_NEON_GRID, true)
            putBoolean(AppSettings.KEY_HAPTICS, true)
            putBoolean(AppSettings.KEY_FIELD_ANIMATIONS, true)
            putFloat(AppSettings.KEY_NEON_INTENSITY, 1.0f)
            putBoolean(AppSettings.KEY_DARK_THEME, true)
            putString(AppSettings.KEY_LANGUAGE, AppLocale.LANG_RU)
        }
    }
}
