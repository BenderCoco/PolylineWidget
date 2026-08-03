#include "UCurveConnectorWidget.h"

#define LOCTEXT_NAMESPACE "UCurveConnectorWidget"

UCurveConnectorWidget::UCurveConnectorWidget()
{
}

TSharedRef<SWidget> UCurveConnectorWidget::RebuildWidget()
{
	MyConnector = SNew(SCurveConnectorWidget)
		.SourceWidget(SourceWidget.Get())
		.TargetWidget(TargetWidget.Get())
		.StrokeColor(StrokeColor)
		.StrokeWidth(StrokeWidth)
		.NumSegments(NumSegments)
		.TangentStrength(TangentStrength)
		.MinTangent(MinTangent);

	return MyConnector.ToSharedRef();
}

void UCurveConnectorWidget::SynchronizeProperties()
{
	Super::SynchronizeProperties();

	if (MyConnector.IsValid())
	{
		MyConnector->SetSourceWidget(SourceWidget.Get());
		MyConnector->SetTargetWidget(TargetWidget.Get());
		MyConnector->SetStrokeColor(StrokeColor);
		MyConnector->SetStrokeWidth(StrokeWidth);
		MyConnector->SetNumSegments(NumSegments);
		MyConnector->SetTangentStrength(TangentStrength);
		MyConnector->SetMinTangent(MinTangent);
	}
}

void UCurveConnectorWidget::ReleaseSlateResources(bool bReleaseChildren)
{
	Super::ReleaseSlateResources(bReleaseChildren);
	MyConnector.Reset();
}

#if WITH_EDITOR
const FText UCurveConnectorWidget::GetPaletteCategory()
{
	return LOCTEXT("PaletteCategory", "Shapes");
}
#endif

#undef LOCTEXT_NAMESPACE
