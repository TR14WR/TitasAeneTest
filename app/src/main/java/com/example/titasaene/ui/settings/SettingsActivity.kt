package com.example.titasaene.ui.settings

import android.os.Bundle
import android.view.View
import android.widget.AdapterView
import android.widget.ArrayAdapter
import android.widget.SeekBar
import android.widget.Spinner
import android.widget.TextView
import androidx.appcompat.app.AppCompatActivity
import androidx.core.content.edit
import com.example.titasaene.R
import com.example.titasaene.core.AppLocale
import com.example.titasaene.core.AppSettings
import com.example.titasaene.core.AppTheme
import com.google.android.material.switchmaterial.SwitchMaterial

class SettingsActivity : AppCompatActivity() {
    override fun onCreate(savedInstanceState: Bundle?) {
        super.onCreate(savedInstanceState)
        setContentView(R.layout.activity_settings)

        val prefs = AppSettings.prefs(this)
        val swGrid = findViewById<SwitchMaterial>(R.id.swNeonGrid)
        val swDarkTheme = findViewById<SwitchMaterial>(R.id.swDarkTheme)
        val swHaptics = findViewById<SwitchMaterial>(R.id.swHaptics)
        val swAnimations = findViewById<SwitchMaterial>(R.id.swFieldAnimations)
        val sbIntensity = findViewById<SeekBar>(R.id.sbIntensity)
        val tvIntensity = findViewById<TextView>(R.id.tvIntensityValue)
        val spLanguage = findViewById<Spinner>(R.id.spLanguage)

        swGrid.isChecked = prefs.getBoolean(AppSettings.KEY_NEON_GRID, true)
        swDarkTheme.isChecked = AppSettings.isDark(this)
        swHaptics.isChecked = prefs.getBoolean(AppSettings.KEY_HAPTICS, true)
        swAnimations.isChecked = prefs.getBoolean(AppSettings.KEY_FIELD_ANIMATIONS, true)

        val tags = arrayOf(AppLocale.LANG_RU, AppLocale.LANG_EN)
        val labels = arrayOf(getString(R.string.language_ru), getString(R.string.language_en))
        spLanguage.adapter = ArrayAdapter(this, android.R.layout.simple_spinner_dropdown_item, labels)
        var languageReady = false
        spLanguage.setSelection(tags.indexOf(AppLocale.currentTag(this)).coerceAtLeast(0))
        languageReady = true
        spLanguage.onItemSelectedListener = object : AdapterView.OnItemSelectedListener {
            override fun onItemSelected(parent: AdapterView<*>?, view: View?, pos: Int, id: Long) {
                if (!languageReady) return
                val tag = tags[pos]
                if (tag == AppLocale.currentTag(this@SettingsActivity)) return
                AppLocale.setLanguage(this@SettingsActivity, tag)
                recreate()
            }
            override fun onNothingSelected(parent: AdapterView<*>?) {}
        }

        val currentIntensity = prefs.getFloat(AppSettings.KEY_NEON_INTENSITY, 1.0f).coerceIn(0.3f, 2.0f)
        sbIntensity.max = 170
        sbIntensity.progress = ((currentIntensity - 0.3f) * 100).toInt().coerceIn(0, 170)
        tvIntensity.text = "%.2f".format(currentIntensity)

        fun saveIntensity(progress: Int) {
            val value = 0.3f + (progress.coerceIn(0, 170) / 100f)
            tvIntensity.text = "%.2f".format(value)
            prefs.edit { putFloat(AppSettings.KEY_NEON_INTENSITY, value) }
        }

        swGrid.setOnCheckedChangeListener { _, v -> prefs.edit { putBoolean(AppSettings.KEY_NEON_GRID, v) } }
        swDarkTheme.setOnCheckedChangeListener { _, v ->
            prefs.edit { putBoolean(AppSettings.KEY_DARK_THEME, v) }
            AppTheme.apply(this)
            recreate()
        }
        swHaptics.setOnCheckedChangeListener { _, v -> prefs.edit { putBoolean(AppSettings.KEY_HAPTICS, v) } }
        swAnimations.setOnCheckedChangeListener { _, v -> prefs.edit { putBoolean(AppSettings.KEY_FIELD_ANIMATIONS, v) } }
        sbIntensity.setOnSeekBarChangeListener(object : SeekBar.OnSeekBarChangeListener {
            override fun onProgressChanged(seekBar: SeekBar?, progress: Int, fromUser: Boolean) {
                if (fromUser) saveIntensity(progress)
            }
            override fun onStartTrackingTouch(seekBar: SeekBar?) {}
            override fun onStopTrackingTouch(seekBar: SeekBar?) {
                seekBar?.let { saveIntensity(it.progress) }
            }
        })

        findViewById<View>(R.id.btnBack).setOnClickListener { finish() }
    }
}
