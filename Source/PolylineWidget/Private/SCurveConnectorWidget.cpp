#include "SCurveConnectorWidget.h"
#include "UCurveConnectorWidget.h"
#include "Components/Widget.h"
#include "Rendering/DrawElements.h"
#include "Styling/CoreStyle.h"

void SCurveConnectorWidget::Construct(const FArguments& InArgs)
{
	SourceWidget    = InArgs._SourceWidget;
	TargetWidget    = InArgs._TargetWidget;
	StrokeColor     = InArgs._StrokeColor;
	StrokeWidth     = InArgs._StrokeWidth;
	NumSegments     = InArgs._NumSegments;
	TangentStrength = InArgs._TangentStrength;
	MinTangent      = InArgs._MinTangent;
	OwningUMGWidget = InArgs._OwningUMGWidget;
}

void SCurveConnectorWidget::SetSourceWidget(TWeakObjectPtr<UWidget> InWidget)             { SourceWidget    = InWidget; }
void SCurveConnectorWidget::SetTargetWidget(TWeakObjectPtr<UWidget> InWidget)             { TargetWidget    = InWidget; }
void SCurveConnectorWidget::SetStrokeColor(const FLinearColor& InColor)                   { StrokeColor     = InColor; }
void SCurveConnectorWidget::SetStrokeWidth(float InWidth)                                 { StrokeWidth     = InWidth; }
void SCurveConnectorWidget::SetNumSegments(int32 InSegments)                              { NumSegments     = InSegments; }
void SCurveConnectorWidget::SetTangentStrength(float InStrength)                          { TangentStrength = InStrength; }
void SCurveConnectorWidget::SetMinTangent(float InMin)                                    { MinTangent      = InMin; }
void SCurveConnectorWidget::SetOwningUMGWidget(TWeakObjectPtr<UCurveConnectorWidget> InOwner) { OwningUMGWidget = InOwner; }

// ─── Tick ────────────────────────────────────────────────────────────────────

void SCurveConnectorWidget::Tick(const FGeometry& AllottedGeometry, const double InCurrentTime, const float InDeltaTime)
{
	if (UCurveConnectorWidget* Owner = OwningUMGWidget.Get())
	{
		Owner->UpdateCanvasSlotToFitCurve();
	}
}

// ─── Bezier helper ────────────────────────────────────────────────────────────

FVector2D SCurveConnectorWidget::EvaluateCubicBezier(
	const FVector2D& P0, const FVector2D& P1,
	const FVector2D& P2, const FVector2D& P3, float T)
{
	const float U  = 1.f - T;
	const float U2 = U * U;
	const float U3 = U2 * U;
	const float T2 = T * T;
	const float T3 = T2 * T;
	return P0 * U3
		 + P1 * (3.f * U2 * T)
		 + P2 * (3.f * U  * T2)
		 + P3 * T3;
}

// ─── Control point computation ────────────────────────────────────────────────

bool SCurveConnectorWidget::ComputeAbsoluteControlPoints(
	FVector2D& OutP0, FVector2D& OutP1,
	FVector2D& OutP2, FVector2D& OutP3) const
{
	const UWidget* SrcWidget = SourceWidget.Get();
	const UWidget* TgtWidget = TargetWidget.Get();

	if (!SrcWidget || !TgtWidget)
	{
		return false;
	}

	const FGeometry SrcGeo = SrcWidget->GetCachedGeometry();
	const FGeometry TgtGeo = TgtWidget->GetCachedGeometry();

	if (SrcGeo.GetAbsoluteSize().IsZero() || TgtGeo.GetAbsoluteSize().IsZero())
	{
		return false;
	}

	const FVector2D SrcAbsPos  = SrcGeo.GetAbsolutePosition();
	const FVector2D SrcAbsSize = SrcGeo.GetAbsoluteSize();
	const FVector2D TgtAbsPos  = TgtGeo.GetAbsolutePosition();
	const FVector2D TgtAbsSize = TgtGeo.GetAbsoluteSize();

	OutP0 = SrcAbsPos + SrcAbsSize * 0.5f;
	OutP3 = TgtAbsPos + TgtAbsSize * 0.5f;

	const float Handle = FMath::Max(FMath::Abs(OutP3.X - OutP0.X) * TangentStrength, MinTangent);
	OutP1 = FVector2D(OutP0.X + Handle, OutP0.Y);
	OutP2 = FVector2D(OutP3.X - Handle, OutP3.Y);

	return true;
}

// ─── Shared sampling helper ───────────────────────────────────────────────────

bool SCurveConnectorWidget::SampleCurve(TArray<FVector2D>& OutAbsSamples, FVector2D& OutAbsMin, FVector2D& OutAbsMax) const
{
	FVector2D AbsP0, AbsP1, AbsP2, AbsP3;
	if (!ComputeAbsoluteControlPoints(AbsP0, AbsP1, AbsP2, AbsP3))
	{
		return false;
	}

	const int32 Segs = FMath::Max(NumSegments, 2);
	OutAbsSamples.Reset(Segs + 1);

	OutAbsMin = AbsP0;
	OutAbsMax = AbsP0;

	for (int32 i = 0; i <= Segs; ++i)
	{
		const float T = static_cast<float>(i) / static_cast<float>(Segs);
		const FVector2D S = EvaluateCubicBezier(AbsP0, AbsP1, AbsP2, AbsP3, T);
		OutAbsSamples.Add(S);
		OutAbsMin.X = FMath::Min(OutAbsMin.X, S.X);
		OutAbsMin.Y = FMath::Min(OutAbsMin.Y, S.Y);
		OutAbsMax.X = FMath::Max(OutAbsMax.X, S.X);
		OutAbsMax.Y = FMath::Max(OutAbsMax.Y, S.Y);
	}

	return true;
}

// ─── Public AABB accessor ─────────────────────────────────────────────────────

bool SCurveConnectorWidget::ComputeAbsoluteCurveBounds(FVector2D& OutAbsMin, FVector2D& OutAbsMax) const
{
	TArray<FVector2D> Samples;
	return SampleCurve(Samples, OutAbsMin, OutAbsMax);
}

bool SCurveConnectorWidget::ComputeAbsoluteEndpoints(FVector2D& OutAbsP0, FVector2D& OutAbsP3) const
{
	FVector2D P0, P1, P2, P3;
	if (!ComputeAbsoluteControlPoints(P0, P1, P2, P3))
	{
		return false;
	}
	OutAbsP0 = P0;
	OutAbsP3 = P3;
	return true;
}

// ─── Layout ───────────────────────────────────────────────────────────────────

FVector2D SCurveConnectorWidget::ComputeDesiredSize(float LayoutScaleMultiplier) const
{
	TArray<FVector2D> Samples;
	FVector2D AbsMin, AbsMax;
	if (!SampleCurve(Samples, AbsMin, AbsMax))
	{
		return FVector2D::ZeroVector;
	}

	const FVector2D AbsSize = AbsMax - AbsMin;
	const float Scale = FMath::Max(LayoutScaleMultiplier, KINDA_SMALL_NUMBER);
	return AbsSize / Scale;
}

// ─── Paint ────────────────────────────────────────────────────────────────────

int32 SCurveConnectorWidget::OnPaint(const FPaintArgs& Args, const FGeometry& AllottedGeometry,
	const FSlateRect& MyCullingRect, FSlateWindowElementList& OutDrawElements,
	int32 LayerId, const FWidgetStyle& InWidgetStyle, bool bParentEnabled) const
{
	TArray<FVector2D> AbsSamples;
	FVector2D AbsMin, AbsMax;
	if (!SampleCurve(AbsSamples, AbsMin, AbsMax))
	{
		return LayerId;
	}

	TArray<FVector2D> LocalPoints;
	LocalPoints.Reserve(AbsSamples.Num());
	for (const FVector2D& AbsPt : AbsSamples)
	{
		LocalPoints.Add(AllottedGeometry.AbsoluteToLocal(AbsPt));
	}

	const ESlateDrawEffect DrawEffects = bParentEnabled ? ESlateDrawEffect::None : ESlateDrawEffect::DisabledEffect;

	FSlateDrawElement::MakeLines(
		OutDrawElements,
		LayerId,
		AllottedGeometry.ToPaintGeometry(),
		LocalPoints,
		DrawEffects,
		StrokeColor,
		true,
		StrokeWidth
	);

	return LayerId;
}
