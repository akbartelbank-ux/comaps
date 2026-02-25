package app.organicmaps.destinations;

import android.view.View;
import androidx.annotation.NonNull;
import androidx.annotation.Nullable;
import androidx.recyclerview.widget.RecyclerView;
import app.organicmaps.R;
import app.organicmaps.sdk.bookmarks.data.MapObject;
import app.organicmaps.widget.recycler.RecyclerClickListener;
import com.google.android.material.imageview.ShapeableImageView;
import com.google.android.material.textview.MaterialTextView;

public class Holders
{
  static abstract class BaseRecentDestinationViewHolder extends RecyclerView.ViewHolder
  {
    @NonNull
    private final View mView;

    public BaseRecentDestinationViewHolder(@NonNull View itemView)
    {
      super(itemView);
      mView = itemView;
    }

    void setOnClickListener(@Nullable RecyclerClickListener listener)
    {
      mView.setOnClickListener(v -> {
        if (listener != null)
          listener.onItemClick(v, getBindingAdapterPosition());
      });
    }
  }

  public static class RecentDestinationViewHolder extends BaseRecentDestinationViewHolder
  {
    @NonNull
    private final ShapeableImageView mIcon;
    @NonNull
    private final MaterialTextView mTitle;
    @NonNull
    private final MaterialTextView mSubTitle;

    RecentDestinationViewHolder(@NonNull View itemView)
    {
      super(itemView);
      mIcon = itemView.findViewById(R.id.destination_icon);
      mTitle = itemView.findViewById(R.id.destination_title);
      mSubTitle = itemView.findViewById(R.id.destination_subtitle);
    }

    public void setInfo(MapObject destinationInfo)
    {
      mTitle.setText(destinationInfo.getTitle());
      mSubTitle.setText(destinationInfo.getSubtitle());
    }
  }
}
