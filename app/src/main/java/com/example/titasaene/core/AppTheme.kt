package com.example.titasaene.core

import android.content.Context
import androidx.appcompat.app.AppCompatDelegate

object AppTheme {
    fun apply(context: Context) {
        AppCompatDelegate.setDefaultNightMode(
            if (AppSettings.isDark(context)) AppCompatDelegate.MODE_NIGHT_YES
            else AppCompatDelegate.MODE_NIGHT_NO
        )
    }
}
