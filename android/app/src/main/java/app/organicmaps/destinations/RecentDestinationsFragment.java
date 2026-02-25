package app.organicmaps.destinations;

import android.os.Bundle;
import android.view.View;
import androidx.activity.result.ActivityResultLauncher;
import androidx.annotation.CallSuper;
import androidx.annotation.LayoutRes;
import androidx.annotation.NonNull;
import androidx.annotation.Nullable;
import androidx.recyclerview.widget.RecyclerView;
import app.organicmaps.R;
import app.organicmaps.adapter.OnItemClickListener;
import app.organicmaps.base.BaseMwmRecyclerFragment;
import app.organicmaps.sdk.Framework;
import app.organicmaps.sdk.bookmarks.data.MapObject;
import app.organicmaps.sdk.routing.RoutingController;
import app.organicmaps.util.SharingUtils;
import app.organicmaps.widget.PlaceholderView;
import app.organicmaps.widget.recycler.DividerItemDecorationWithPadding;
import java.util.List;

public class RecentDestinationsFragment extends BaseMwmRecyclerFragment<RecentDestinationsAdapter>
  implements OnItemClickListener<MapObject>
{
  private static final String TAG = RecentDestinationsFragment.class.getSimpleName();

  private ActivityResultLauncher<SharingUtils.SharingIntent> shareLauncher;

  @Override
  @LayoutRes
  protected int getLayoutRes()
  {
    return R.layout.fragment_recent_destinations;
  }

  @NonNull
  @Override
  protected RecentDestinationsAdapter createAdapter()
  {
    List<MapObject> items = RoutingController.get().getRecentDestinations();
    return new RecentDestinationsAdapter(requireContext(), items);
  }

  @CallSuper
  @Override
  public void onViewCreated(@NonNull View view, @Nullable Bundle savedInstanceState)
  {
    super.onViewCreated(view, savedInstanceState);

    getAdapter().setOnClickListener(this);

    RecyclerView rw = getRecyclerView();
    if (rw == null)
      return;

    rw.setNestedScrollingEnabled(false);
    RecyclerView.ItemDecoration decor = new DividerItemDecorationWithPadding(requireContext());
    rw.addItemDecoration(decor);
  }

  @Override
  public void onStart()
  {
    super.onStart();
  }

  @Override
  public void onStop()
  {
    super.onStop();
  }

  @Override
  public void onResume()
  {
    super.onResume();
    getAdapter().notifyDataSetChanged();
  }

  @Override
  public void onPause()
  {
    super.onPause();
  }

  @Override
  public void onDestroyView()
  {
    super.onDestroyView();
  }

  @Override
  protected void setupPlaceholder(@Nullable PlaceholderView placeholder)
  {
    // A placeholder is not needed on this screen.
  }

  @Override
  public void onItemClick(@NonNull View v, @NonNull MapObject item)
  {
    // Show feature on map.
    Framework.nativeShowFeature(item.getFeatureId());

    // Close activity.
    getActivity().finish();
  }
}
