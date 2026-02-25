package app.organicmaps.destinations;

import android.content.Context;
import android.view.LayoutInflater;
import android.view.View;
import android.view.ViewGroup;
import androidx.annotation.NonNull;
import androidx.annotation.Nullable;
import androidx.recyclerview.widget.RecyclerView;
import app.organicmaps.R;
import app.organicmaps.adapter.OnItemClickListener;
import app.organicmaps.sdk.bookmarks.data.MapObject;

import java.util.List;

public class RecentDestinationsAdapter extends RecyclerView.Adapter<Holders.RecentDestinationViewHolder>
{
  @NonNull
  private final List<MapObject> mDestinations;
  OnItemClickListener<MapObject> mClickListener;

  RecentDestinationsAdapter(@NonNull Context context, @NonNull List<MapObject> destinations)
  {
    super();
    mDestinations = destinations;
  }

  @NonNull
  @Override
  public Holders.RecentDestinationViewHolder onCreateViewHolder(ViewGroup parent, int viewType)
  {
    LayoutInflater inflater = LayoutInflater.from(parent.getContext());
    View holderView = inflater.inflate(R.layout.item_recent_destination, parent, false);
    Holders.RecentDestinationViewHolder holder = new Holders.RecentDestinationViewHolder(holderView);
    holder.setOnClickListener((v, position) -> {
      mClickListener.onItemClick(v, mDestinations.get(position));
    });

    return holder;
  }

  @Override
  public void onBindViewHolder(@NonNull Holders.RecentDestinationViewHolder holder, int position)
  {
    holder.setInfo(mDestinations.get(position));
  }

  @Override
  public int getItemCount()
  {
    return mDestinations.size();
  }

  public void setOnClickListener(@Nullable OnItemClickListener<MapObject> listener)
  {
    mClickListener = listener;
  }
}
