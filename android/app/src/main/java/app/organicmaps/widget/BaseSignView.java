package app.organicmaps.widget;

import android.content.Context;
import android.graphics.Canvas;
import android.graphics.Paint;
import android.graphics.Typeface;
import android.util.AttributeSet;
import android.view.Gravity;
import android.view.MotionEvent;
import android.widget.FrameLayout;
import android.widget.TextView;

import androidx.annotation.NonNull;
import androidx.annotation.Nullable;
import androidx.core.widget.TextViewCompat;

public abstract class BaseSignView extends FrameLayout
{
  private float mBorderWidthRatio = 0.1f;
  protected void setBorderWidthRatio(float ratio)
  {
    mBorderWidthRatio = ratio;
  }

  private float mBorderInsetRatio = 0f;
  protected void setBorderInsetRatio(float ratio)
  {
    mBorderInsetRatio = ratio;
  }

  // colors
  protected int mBackgroundColor;
  protected int mBorderColor;
  protected int mAlertColor;
  protected int mTextColor;
  protected int mTextAlertColor;

  // paints
  protected final Paint mBackgroundPaint;
  protected final Paint mBorderPaint;

  // geometry
  protected float mWidth;
  protected float mHeight;
  protected float mRadius;
  protected float mBorderWidth;
  protected float mBorderRadius;

  private final TextView mTextView;

  public BaseSignView(Context ctx, @Nullable AttributeSet attrs)
  {
    super(ctx, attrs);
    // enable FrameLayout to call onDraw()
    setWillNotDraw(false);

    mBackgroundPaint = new Paint(Paint.ANTI_ALIAS_FLAG);
    mBorderPaint = new Paint(Paint.ANTI_ALIAS_FLAG);
    mBorderPaint.setStyle(Paint.Style.STROKE);

    mTextView = new TextView(ctx);
    mTextView.setGravity(Gravity.CENTER);
    mTextView.setTypeface(Typeface.create(Typeface.DEFAULT, Typeface.BOLD));
    mTextView.setIncludeFontPadding(false);
    mTextView.setMaxLines(1);
    int padding = (int) (8 * ctx.getResources().getDisplayMetrics().density);
    mTextView.setPadding(padding, 0, padding, 0);
    // make TextView show tabular numbers, so that digits have equal width
    // otherwise numbers will be jerky when "1" appears and disappears, since it's thinnest
    mTextView.setFontFeatureSettings("tnum");
    // auto-size text (since speed might contain 1, 2 or 3 digits)
    TextViewCompat.setAutoSizeTextTypeWithDefaults(mTextView, TextViewCompat.AUTO_SIZE_TEXT_TYPE_UNIFORM);
    addView(mTextView, new FrameLayout.LayoutParams(
        FrameLayout.LayoutParams.MATCH_PARENT,
        FrameLayout.LayoutParams.MATCH_PARENT)
    );
  }

  protected void setColors(int backgroundColor, int borderColor, int alertColor, int textColor, int textAlertColor)
  {
    mBackgroundColor = backgroundColor;
    mBorderColor = borderColor;
    mAlertColor = alertColor;
    mTextColor = textColor;
    mTextAlertColor = textAlertColor;

    mBackgroundPaint.setColor(mBackgroundColor);
    mBorderPaint.setColor(mBorderColor);
    mTextView.setTextColor(mTextColor);
  }

  protected void updateLabel()
  {
    String text = getValueString();
    if (text == null)
    {
      mTextView.setVisibility(GONE);
      return;
    }
    mTextView.setVisibility(VISIBLE);
    mTextView.setText(text);
    mTextView.setTextColor(isAlert() ? mTextAlertColor : mTextColor);
  }

  @Override
  protected void onSizeChanged(int width, int height, int oldWidth, int oldHeight)
  {
    super.onSizeChanged(width, height, oldWidth, oldHeight);
    final float paddingX = getPaddingLeft() + getPaddingRight();
    final float paddingY = getPaddingTop() + getPaddingBottom();
    mWidth = width - paddingX;
    mHeight = height - paddingY;
    mRadius = Math.min(mWidth, mHeight) / 2f;
    mBorderWidth = mRadius * mBorderWidthRatio;
    // subtract half the stroke PLUS the extra inset
    final float gap = mRadius * mBorderInsetRatio;
    mBorderRadius = mRadius - (mBorderWidth / 2f) - gap;
  }

  @Override
  protected void onDraw(@NonNull Canvas canvas)
  {
    if (getValueString() == null)
      return;
    final float cx = mWidth / 2f;
    final float cy = mHeight / 2f;

    // background & border
    boolean alert = isAlert();
    mBackgroundPaint.setColor(alert ? mAlertColor : mBackgroundColor);
    canvas.drawCircle(cx, cy, mRadius, mBackgroundPaint);
    if (!alert)
    {
      mBorderPaint.setStrokeWidth(mBorderWidth);
      mBorderPaint.setColor(mBorderColor);
      canvas.drawCircle(cx, cy, mBorderRadius, mBorderPaint);
    }
  }

  @Override
  public boolean onTouchEvent(@NonNull MotionEvent e)
  {
    final float cx = mWidth / 2f, cy = mHeight / 2f;
    final float dx = e.getX() - cx, dy = e.getY() - cy;
    if ((dx * dx) + (dy * dy) <= (mRadius * mRadius))
    {
      performClick();
      return true;
    }
    return false;
  }

  @Override
  public boolean performClick()
  {
    super.performClick();
    return false;
  }

  /** child must return the string to draw, or null if nothing */
  @Nullable
  protected abstract String getValueString();

  /** child decides if this is in "alert" state */
  protected abstract boolean isAlert();
}
