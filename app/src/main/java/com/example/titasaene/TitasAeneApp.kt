package com.example.titasaene

import android.app.Application
import com.example.titasaene.core.AppLocale
import com.example.titasaene.core.AppTheme

class TitasAeneApp : Application() {
    override fun onCreate() {
        super.onCreate()
        AppTheme.apply(this)
        AppLocale.apply(this)
    }
}
