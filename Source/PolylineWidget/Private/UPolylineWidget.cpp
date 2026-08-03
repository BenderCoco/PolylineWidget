#include "UPolylineWidget.h"

#define LOCTEXT_NAMESPACE "UPolylineWidget"

UPolylineWidget::UPolylineWidget()
{
}

TSharedRef<SWidget> UPolylineWidget::RebuildWidget()
{
	MyPolyline = SNew(SPolylineWidget)
		.Points(Points)
		.StrokeColor(StrokeColor)
		.StrokeWidth(StrokeWidth)
		.FillColor(FillColor)
		.bShowVertices(bShowVertices)
		.VertexRadius(VertexRadius)
		.VertexColor(VertexColor);

	return MyPolyline.ToSharedRef();
}

void UPolylineWidget::SynchronizeProperties()
{
	Super::SynchronizeProperties();

	if (MyPolyline.IsValid())
	{
		MyPolyline->SetPoints(Points);
		MyPolyline->SetStrokeColor(StrokeColor);
		MyPolyline->SetStrokeWidth(StrokeWidth);
		MyPolyline->SetFillColor(FillColor);
		MyPolyline->SetShowVertices(bShowVertices);
		MyPolyline->SetVertexRadius(VertexRadius);
		MyPolyline->SetVertexColor(VertexColor);
	}
}

void UPolylineWidget::ReleaseSlateResources(bool bReleaseChildren)
{
	Super::ReleaseSlateResources(bReleaseChildren);
	MyPolyline.Reset();
}

#if WITH_EDITOR
const FText UPolylineWidget::GetPaletteCategory()
{
	return LOCTEXT("PaletteCategory", "Shapes");
}
#endif

#undef LOCTEXT_NAMESPACE
