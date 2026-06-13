package com.example.titasaene.core

import android.content.Context
import androidx.appcompat.app.AppCompatDelegate
import androidx.core.content.edit
import androidx.core.os.LocaleListCompat

object AppLocale {
    const val LANG_RU = "ru"
    const val LANG_EN = "en"

    fun apply(context: Context) {
        val tag = prefs(context).getString(AppSettings.KEY_LANGUAGE, LANG_RU) ?: LANG_RU
        AppCompatDelegate.setApplicationLocales(LocaleListCompat.forLanguageTags(tag))
    }

    fun setLanguage(context: Context, tag: String) {
        prefs(context).edit { putString(AppSettings.KEY_LANGUAGE, tag) }
        apply(context)
    }

    fun currentTag(context: Context): String =
        prefs(context).getString(AppSettings.KEY_LANGUAGE, LANG_RU) ?: LANG_RU

    private fun prefs(context: Context) = AppSettings.prefs(context)
}
