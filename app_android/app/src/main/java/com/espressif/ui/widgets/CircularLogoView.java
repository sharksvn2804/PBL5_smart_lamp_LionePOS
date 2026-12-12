package com.espressif.ui.widgets;

import android.content.Context;
import android.graphics.Outline;
import android.util.AttributeSet;
import android.view.View;
import android.view.ViewOutlineProvider;

import androidx.appcompat.widget.AppCompatImageView;

/** Displays the group badge without the square corners of the source image. */
public class CircularLogoView extends AppCompatImageView {
    public CircularLogoView(Context context) {
        this(context, null);
    }

    public CircularLogoView(Context context, AttributeSet attrs) {
        this(context, attrs, 0);
    }

    public CircularLogoView(Context context, AttributeSet attrs, int defStyleAttr) {
        super(context, attrs, defStyleAttr);
        setScaleType(ScaleType.CENTER_CROP);
        setOutlineProvider(new ViewOutlineProvider() {
            @Override
            public void getOutline(View view, Outline outline) {
                int size = Math.min(view.getWidth(), view.getHeight());
                int left = (view.getWidth() - size) / 2;
                int top = (view.getHeight() - size) / 2;
                outline.setOval(left, top, left + size, top + size);
            }
        });
        setClipToOutline(true);
    }

    @Override
    protected void onSizeChanged(int w, int h, int oldw, int oldh) {
        super.onSizeChanged(w, h, oldw, oldh);
        invalidateOutline();
    }
}
