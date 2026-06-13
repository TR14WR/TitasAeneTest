package com.example.titasaene.core

import android.content.Context
import android.content.Intent
import com.example.titasaene.ui.game.GameNativeActivity

object AppSettings {
    const val PREFS = "settings"
    const val KEY_NEON_GRID = "neon_grid"
    const val KEY_HAPTICS = "haptics"
    const val KEY_FIELD_ANIMATIONS = "field_animations"
    const val KEY_NEON_INTENSITY = "neon_intensity"
    const val KEY_TUTORIAL_DONE = "tutorial_done"
    const val KEY_DARK_THEME = "dark_theme"
    const val KEY_LANGUAGE = "language"

    fun prefs(context: Context) =
        context.getSharedPreferences(PREFS, Context.MODE_PRIVATE)

    fun isDark(context: Context) =
        prefs(context).getBoolean(KEY_DARK_THEME, true)

    fun fillGameIntent(context: Context, intent: Intent, tutorialMode: Boolean = false) {
        val p = prefs(context)
        intent.putExtra(GameNativeActivity.EXTRA_NEON_GRID, p.getBoolean(KEY_NEON_GRID, true))
        intent.putExtra(GameNativeActivity.EXTRA_HAPTICS, p.getBoolean(KEY_HAPTICS, true))
        intent.putExtra(GameNativeActivity.EXTRA_FIELD_ANIMATIONS, p.getBoolean(KEY_FIELD_ANIMATIONS, true))
        intent.putExtra(GameNativeActivity.EXTRA_NEON_INTENSITY, p.getFloat(KEY_NEON_INTENSITY, 1.0f))
        intent.putExtra(GameNativeActivity.EXTRA_LIGHT_THEME, !isDark(context))
        intent.putExtra(GameNativeActivity.EXTRA_TUTORIAL_MODE, tutorialMode)
    }
}
