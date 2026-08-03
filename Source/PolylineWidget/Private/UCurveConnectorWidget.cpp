#include "UCurveConnectorWidget.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"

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
		.MinTangent(MinTangent)
		.OwningUMGWidget(MakeWeakObjectPtr(this));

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
		MyConnector->SetOwningUMGWidget(MakeWeakObjectPtr(this));
	}
}

void UCurveConnectorWidget::UpdateCanvasSlotToFitCurve()
{
	if (!bAutoFitCanvasSlot)
	{
		return;
	}

	UCanvasPanelSlot* CanvasSlot = Cast<UCanvasPanelSlot>(Slot);
	if (!CanvasSlot)
	{
		return;
	}

	UCanvasPanel* CanvasPanel = Cast<UCanvasPanel>(CanvasSlot->Parent);
	if (!CanvasPanel)
	{
		return;
	}

	if (!MyConnector.IsValid())
	{
		return;
	}

	FVector2D AbsP0, AbsP3;
	if (!MyConnector->ComputeAbsoluteEndpoints(AbsP0, AbsP3))
	{
		return;
	}

	const FGeometry CanvasGeo = CanvasPanel->GetCachedGeometry();
	if (CanvasGeo.GetLocalSize().IsZero())
	{
		return;
	}

	const FVector2D LocalP0 = CanvasGeo.AbsoluteToLocal(AbsP0);
	const FVector2D LocalP3 = CanvasGeo.AbsoluteToLocal(AbsP3);
	const FVector2D NewSize = LocalP3 - LocalP0;

	// Compute slot Position accounting for anchor and alignment
	// SConstraintCanvas places widget at: AnchorPoint + Position - Size * Alignment
	// So: Position = LocalP0 - AnchorPoint + NewSize * Alignment
	const FAnchorData AnchorData  = CanvasSlot->LayoutData;
	const FVector2D   CanvasSize  = CanvasGeo.GetLocalSize();
	const FVector2D   AnchorPoint(
		AnchorData.Anchors.Minimum.X * CanvasSize.X,
		AnchorData.Anchors.Minimum.Y * CanvasSize.Y
	);
	const FVector2D NewPosition = LocalP0 - AnchorPoint + NewSize * AnchorData.Alignment;

	// Only update when values change; invalidate Canvas layout so AllottedGeometry refreshes
	const FVector2D OldPosition = CanvasSlot->GetPosition();
	const FVector2D OldSize     = CanvasSlot->GetSize();

	if (!OldPosition.Equals(NewPosition, 0.5f) || !OldSize.Equals(NewSize, 0.5f))
	{
		CanvasSlot->SetPosition(NewPosition);
		CanvasSlot->SetSize(NewSize);

		if (TSharedPtr<SWidget> SlateCanvas = CanvasPanel->GetCachedWidget())
		{
			SlateCanvas->Invalidate(EInvalidateWidgetReason::Layout);
		}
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
