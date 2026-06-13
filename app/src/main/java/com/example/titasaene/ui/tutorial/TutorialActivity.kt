package com.example.titasaene.ui.tutorial

import android.content.Intent
import android.os.Bundle
import android.view.View
import android.widget.LinearLayout
import android.widget.TextView
import androidx.appcompat.app.AppCompatActivity
import androidx.core.content.edit
import com.example.titasaene.R
import com.example.titasaene.core.AppSettings
import com.example.titasaene.ui.game.GameNativeActivity
import com.google.android.material.button.MaterialButton

class TutorialActivity : AppCompatActivity() {
    private lateinit var content: LinearLayout
    private lateinit var progress: TextView
    private lateinit var btnNext: MaterialButton
    private lateinit var btnPrev: View
    private var step = 0

    override fun onCreate(savedInstanceState: Bundle?) {
        super.onCreate(savedInstanceState)
        setContentView(R.layout.activity_tutorial)
        content = findViewById(R.id.tutorial_content)
        progress = findViewById(R.id.tv_tutorial_progress)
        btnNext = findViewById(R.id.btn_tutorial_next)
        btnPrev = findViewById(R.id.btn_tutorial_prev)

        findViewById<View>(R.id.btn_tutorial_back).setOnClickListener { finish() }
        btnPrev.setOnClickListener { if (step > 0) { step--; render() } }
        btnNext.setOnClickListener {
            if (step < TutorialData.slides.lastIndex) { step++; render() } else openPractice()
        }
        step = savedInstanceState?.getInt(KEY_STEP) ?: 0
        render()
    }

    override fun onSaveInstanceState(outState: Bundle) {
        super.onSaveInstanceState(outState)
        outState.putInt(KEY_STEP, step)
    }

    private fun render() {
        val total = TutorialData.slides.size
        TutorialUi.showSlide(this, content, TutorialData.slides[step])
        progress.text = getString(R.string.tutorial_progress, step + 1, total)
        btnPrev.isEnabled = step > 0
        btnNext.text = getString(
            if (step == TutorialData.slides.lastIndex) R.string.tutorial_start_practice
            else R.string.tutorial_next
        )
    }

    private fun openPractice() {
        AppSettings.prefs(this).edit { putBoolean(AppSettings.KEY_TUTORIAL_DONE, true) }
        startActivity(Intent(this, GameNativeActivity::class.java).apply {
            AppSettings.fillGameIntent(this@TutorialActivity, this, tutorialMode = true)
        })
        finish()
    }

    companion object {
        private const val KEY_STEP = "tutorial_step"
    }
}
