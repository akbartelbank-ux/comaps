package app.organicmaps.destinations;

import android.app.Activity;
import android.content.Intent;
import androidx.annotation.CallSuper;
import androidx.annotation.NonNull;
import androidx.fragment.app.Fragment;
import app.organicmaps.R;
import app.organicmaps.base.BaseToolbarActivity;

public class RecentDestinationsActivity extends BaseToolbarActivity
{
  @CallSuper
  @Override
  public void onResume()
  {
    super.onResume();
  }

  @CallSuper
  @Override
  public void onPause()
  {
    super.onPause();
  }

  @Override
  protected Class<? extends Fragment> getFragmentClass()
  {
    return RecentDestinationsFragment.class;
  }

  @Override
  protected int getContentLayoutResId()
  {
    return R.layout.recent_destinations_activity;
  }

  public static void start(@NonNull Activity context)
  {
    Intent intent = new Intent(context, RecentDestinationsActivity.class);
    context.startActivity(intent);
  }
}
