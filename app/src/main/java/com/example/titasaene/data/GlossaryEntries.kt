package com.example.titasaene.data

import androidx.annotation.StringRes
import com.example.titasaene.R
import com.example.titasaene.ui.glossary.GlossaryHexView

object GlossaryEntries {
    data class Row(
        @param:StringRes val titleRes: Int,
        val kind: GlossaryHexView.Kind,
        @param:StringRes val descRes: Int
    )

    val tiles = listOf(
        Row(R.string.glossary_name_concrete, GlossaryHexView.Kind.TILE_CONCRETE, R.string.glossary_tile_concrete),
        Row(R.string.glossary_name_ice, GlossaryHexView.Kind.TILE_ICE, R.string.glossary_tile_ice),
        Row(R.string.glossary_name_lava, GlossaryHexView.Kind.TILE_LAVA, R.string.glossary_tile_lava),
        Row(R.string.glossary_name_obsidian, GlossaryHexView.Kind.TILE_OBSIDIAN, R.string.glossary_tile_obsidian),
        Row(R.string.glossary_name_wall, GlossaryHexView.Kind.TILE_WALL, R.string.glossary_tile_wall),
        Row(R.string.glossary_name_entrance, GlossaryHexView.Kind.TILE_ENTRANCE, R.string.glossary_tile_entrance),
        Row(R.string.glossary_name_exit, GlossaryHexView.Kind.TILE_EXIT, R.string.glossary_tile_exit),
        Row(R.string.glossary_name_altar, GlossaryHexView.Kind.TILE_ALTAR, R.string.glossary_tile_altar),
    )

    val enemies = listOf(
        Row(R.string.glossary_name_scout, GlossaryHexView.Kind.ENEMY_SCOUT, R.string.glossary_enemy_scout),
        Row(R.string.glossary_name_lancer, GlossaryHexView.Kind.ENEMY_LANCER, R.string.glossary_enemy_lancer),
        Row(R.string.glossary_name_shock, GlossaryHexView.Kind.ENEMY_SHOCK, R.string.glossary_enemy_shock),
        Row(R.string.glossary_name_unknown, GlossaryHexView.Kind.ENEMY_UNKNOWN, R.string.glossary_enemy_unknown),
        Row(R.string.glossary_name_turret, GlossaryHexView.Kind.ENEMY_TURRET, R.string.glossary_enemy_turret),
    )

    val items = listOf(
        Row(R.string.glossary_name_grenade, GlossaryHexView.Kind.ITEM_GRENADE, R.string.glossary_item_grenade),
        Row(R.string.glossary_name_cryo, GlossaryHexView.Kind.ITEM_CRYO, R.string.glossary_item_cryo),
        Row(R.string.glossary_name_molotov, GlossaryHexView.Kind.ITEM_MOLOTOV, R.string.glossary_item_molotov),
        Row(R.string.glossary_name_exterminator, GlossaryHexView.Kind.ITEM_EXTERMINATOR, R.string.glossary_item_exterminator),
        Row(R.string.glossary_name_stasis, GlossaryHexView.Kind.ITEM_STASIS, R.string.glossary_item_stasis),
        Row(R.string.glossary_name_phase, GlossaryHexView.Kind.ITEM_PHASE, R.string.glossary_item_phase),
    )
}
