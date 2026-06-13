package com.example.titasaene.ui.glossary

import android.content.Context
import android.graphics.Canvas
import android.graphics.Paint
import android.graphics.Path
import android.util.AttributeSet
import android.view.View
import kotlin.math.cos
import kotlin.math.min
import kotlin.math.sin

/** РњРёРЅРё-РїСЂРµРІСЊСЋ РєР°Рє РЅР° РїРѕР»Рµ: flat-top РіРµРєСЃ + Р·Р°Р·РѕСЂ. */
class GlossaryHexView @JvmOverloads constructor(
    context: Context,
    attrs: AttributeSet? = null
) : View(context, attrs) {

    enum class Kind {
        TILE_CONCRETE,
        TILE_ICE,
        TILE_LAVA,
        TILE_OBSIDIAN,
        TILE_WALL,
        TILE_ENTRANCE,
        TILE_EXIT,
        TILE_ALTAR,
        ENEMY_SCOUT,
        ENEMY_LANCER,
        ENEMY_SHOCK,
        ENEMY_UNKNOWN,
        ENEMY_TURRET,
        ITEM_GRENADE,
        ITEM_CRYO,
        ITEM_MOLOTOV,
        ITEM_SHOCK,
        ITEM_EXTERMINATOR,
        ITEM_STASIS,
        ITEM_PHASE,
        PLAYER
    }

    var kind: Kind = Kind.TILE_CONCRETE
        set(value) {
            field = value
            invalidate()
        }

    private val paint = Paint(Paint.ANTI_ALIAS_FLAG)

    override fun onDraw(canvas: Canvas) {
        super.onDraw(canvas)
        val cx = width / 2f
        val cy = height / 2f
        val r = min(width, height) * 0.22f

        when (kind) {
            Kind.TILE_CONCRETE -> draw_tile(canvas, cx, cy, r, 0xFF8C939F.toInt())
            Kind.TILE_ICE -> {
                draw_tile(canvas, cx, cy, r, 0xFF1A73FF.toInt())
                draw_ice_waves(canvas, cx, cy, r)
            }
            Kind.TILE_LAVA -> {
                draw_tile(canvas, cx, cy, r, 0xFFFF3300.toInt())
                draw_lava_bubbles(canvas, cx, cy, r)
            }
            Kind.TILE_OBSIDIAN -> draw_tile(canvas, cx, cy, r, 0xFF5A1A8C.toInt())
            Kind.TILE_WALL -> draw_tile(canvas, cx, cy, r, 0xFF0D0D10.toInt())
            Kind.TILE_ENTRANCE -> {
                draw_tile(canvas, cx, cy, r, 0xFF33FF55.toInt())
                draw_stairs(canvas, cx, cy, r, false)
            }
            Kind.TILE_EXIT -> {
                draw_tile(canvas, cx, cy, r, 0xFFFFEE22.toInt())
                draw_stairs(canvas, cx, cy, r, true)
            }
            Kind.TILE_ALTAR -> {
                draw_tile(canvas, cx, cy, r, 0xFFD9CCFF.toInt())
                draw_altar_symbol(canvas, cx, cy, r)
            }
            Kind.ENEMY_SCOUT -> draw_entity(canvas, cx, cy, r, 0xFF8C939F.toInt(), 0xFFFF2640.toInt(), 0.65f)
            Kind.ENEMY_LANCER -> draw_entity(canvas, cx, cy, r, 0xFF8C939F.toInt(), 0xFFFF8C26.toInt(), 0.65f)
            Kind.ENEMY_SHOCK -> draw_entity(canvas, cx, cy, r, 0xFF8C939F.toInt(), 0xFFF2F2FF.toInt(), 0.65f)
            Kind.ENEMY_UNKNOWN -> draw_entity(canvas, cx, cy, r, 0xFF8C939F.toInt(), 0xFF55E060.toInt(), 0.65f)
            Kind.ENEMY_TURRET -> draw_entity(canvas, cx, cy, r, 0xFF8C939F.toInt(), 0xFFBF33D9.toInt(), 0.70f)
            Kind.ITEM_GRENADE -> draw_entity(canvas, cx, cy, r, 0xFF8C939F.toInt(), 0xFF101010.toInt(), 0.35f)
            Kind.ITEM_CRYO -> draw_entity(canvas, cx, cy, r, 0xFF8C939F.toInt(), 0xFF1A73FF.toInt(), 0.35f)
            Kind.ITEM_MOLOTOV -> draw_entity(canvas, cx, cy, r, 0xFF8C939F.toInt(), 0xFFFF3300.toInt(), 0.35f)
            Kind.ITEM_SHOCK -> draw_entity(canvas, cx, cy, r, 0xFF8C939F.toInt(), 0xFFF2F2F2.toInt(), 0.35f)
            Kind.ITEM_EXTERMINATOR -> draw_entity(canvas, cx, cy, r, 0xFF8C939F.toInt(), 0xFFFFD933.toInt(), 0.40f)
            Kind.ITEM_STASIS -> draw_entity(canvas, cx, cy, r, 0xFF8C939F.toInt(), 0xFF8C33FF.toInt(), 0.35f)
            Kind.ITEM_PHASE -> draw_entity(canvas, cx, cy, r, 0xFF8C939F.toInt(), 0xFF33FFE8.toInt(), 0.35f)
            Kind.PLAYER -> draw_entity(canvas, cx, cy, r, 0xFF8C939F.toInt(), 0xFF00FFFF.toInt(), 0.70f)
        }
    }

    private fun draw_tile(canvas: Canvas, cx: Float, cy: Float, r: Float, color: Int) {
        draw_hex(canvas, cx, cy, r, color)
    }

    private fun draw_entity(
        canvas: Canvas,
        cx: Float,
        cy: Float,
        r: Float,
        floor_color: Int,
        entity_color: Int,
        entity_scale: Float
    ) {
        draw_hex(canvas, cx, cy, r, floor_color)
        draw_hex(canvas, cx, cy, r * entity_scale, entity_color)
    }

    private fun draw_stairs(canvas: Canvas, cx: Float, cy: Float, r: Float, yellow: Boolean) {
        paint.style = Paint.Style.FILL
        paint.color = if (yellow) 0xCC8C6A00.toInt() else 0xCC0A6630.toInt()
        for (i in 0 until 4) {
            val step = (i + 1f) / 5f
            val yy = cy - r * 0.50f + step * r * 1.05f
            val halfW = r * (0.22f + 0.10f * i)
            canvas.drawRect(cx - halfW, yy - r * 0.04f, cx + halfW, yy + r * 0.04f, paint)
        }
    }

    private fun draw_altar_symbol(canvas: Canvas, cx: Float, cy: Float, r: Float) {
        paint.style = Paint.Style.FILL
        paint.color = 0xFF7A50E8.toInt()
        canvas.drawRect(cx - r * 0.10f, cy - r * 0.20f, cx + r * 0.10f, cy + r * 0.38f, paint)
        paint.color = 0xFFB090FF.toInt()
        draw_hex(canvas, cx, cy + r * 0.42f, r * 0.14f, 0xFFB090FF.toInt())
        paint.color = 0xFF6040C0.toInt()
        canvas.drawRect(cx - r * 0.22f, cy - r * 0.28f, cx + r * 0.22f, cy - r * 0.18f, paint)
    }

    private fun draw_ice_waves(canvas: Canvas, cx: Float, cy: Float, r: Float) {
        paint.style = Paint.Style.FILL
        paint.color = 0xAA8CD8FF.toInt()
        for (w in 0 until 3) {
            val baseY = cy - r * 0.28f + w * r * 0.28f
            for (seg in -2..2) {
                val sx = cx + seg * r * 0.18f
                val sy = baseY + 0.06f * r * sin(seg * 1.4f + w * 0.8f)
                canvas.drawRect(sx - r * 0.16f, sy - r * 0.025f, sx + r * 0.16f, sy + r * 0.025f, paint)
            }
        }
    }

    private fun draw_lava_bubbles(canvas: Canvas, cx: Float, cy: Float, r: Float) {
        paint.style = Paint.Style.FILL
        paint.color = 0xAAFFAA44.toInt()
        for (b in 0 until 5) {
            val phase = b * 1.7f
            val bx = cx + cos(phase) * r * 0.35f
            val by = cy + sin(phase * 1.3f) * r * 0.30f
            val size = r * (0.06f + 0.025f * (b % 3))
            draw_hex(canvas, bx, by, size, 0xAAFFAA44.toInt())
        }
        paint.color = 0x88FF6622.toInt()
        for (s in 0 until 3) {
            val sy = cy - r * 0.20f + s * r * 0.22f
            canvas.drawRect(cx - r * 0.38f, sy - r * 0.02f, cx + r * 0.38f, sy + r * 0.02f, paint)
        }
    }

    private fun draw_hex(canvas: Canvas, cx: Float, cy: Float, radius: Float, color: Int) {
        val path = Path()
        for (i in 0 until 6) {
            val angle = Math.toRadians((60.0 * i))
            val x = cx + radius * cos(angle).toFloat()
            val y = cy + radius * sin(angle).toFloat()
            if (i == 0) path.moveTo(x, y) else path.lineTo(x, y)
        }
        path.close()
        paint.style = Paint.Style.FILL
        paint.color = color
        canvas.drawPath(path, paint)
        paint.style = Paint.Style.STROKE
        paint.strokeWidth = 2f
        paint.color = 0x55FFFFFF
        canvas.drawPath(path, paint)
    }
}
