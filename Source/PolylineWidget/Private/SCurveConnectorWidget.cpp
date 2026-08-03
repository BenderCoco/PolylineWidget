#include "SCurveConnectorWidget.h"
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
}

void SCurveConnectorWidget::SetSourceWidget(TWeakObjectPtr<UWidget> InWidget)   { SourceWidget    = InWidget; }
void SCurveConnectorWidget::SetTargetWidget(TWeakObjectPtr<UWidget> InWidget)   { TargetWidget    = InWidget; }
void SCurveConnectorWidget::SetStrokeColor(const FLinearColor& InColor)         { StrokeColor     = InColor; }
void SCurveConnectorWidget::SetStrokeWidth(float InWidth)                       { StrokeWidth     = InWidth; }
void SCurveConnectorWidget::SetNumSegments(int32 InSegments)                    { NumSegments     = InSegments; }
void SCurveConnectorWidget::SetTangentStrength(float InStrength)                { TangentStrength = InStrength; }
void SCurveConnectorWidget::SetMinTangent(float InMin)                          { MinTangent      = InMin; }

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

// ─── Control point computation (single source of truth) ──────────────────────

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

	OutP0 = FVector2D(SrcAbsPos.X + SrcAbsSize.X, SrcAbsPos.Y + SrcAbsSize.Y * 0.5f);
	OutP3 = FVector2D(TgtAbsPos.X,                 TgtAbsPos.Y + TgtAbsSize.Y * 0.5f);

	const float Handle = FMath::Max(FMath::Abs(OutP3.X - OutP0.X) * TangentStrength, MinTangent);
	OutP1 = FVector2D(OutP0.X + Handle, OutP0.Y);
	OutP2 = FVector2D(OutP3.X - Handle, OutP3.Y);

	return true;
}

// ─── Layout ──────────────────────────────────────────────────────────────────

FVector2D SCurveConnectorWidget::ComputeDesiredSize(float LayoutScaleMultiplier) const
{
	FVector2D AbsP0, AbsP1, AbsP2, AbsP3;
	if (!ComputeAbsoluteControlPoints(AbsP0, AbsP1, AbsP2, AbsP3))
	{
		return FVector2D::ZeroVector;
	}

	const int32 Segs = FMath::Max(NumSegments, 2);
	FVector2D AbsMin = AbsP0;
	FVector2D AbsMax = AbsP0;

	for (int32 i = 1; i <= Segs; ++i)
	{
		const float T    = static_cast<float>(i) / static_cast<float>(Segs);
		const FVector2D S = EvaluateCubicBezier(AbsP0, AbsP1, AbsP2, AbsP3, T);
		AbsMin.X = FMath::Min(AbsMin.X, S.X);
		AbsMin.Y = FMath::Min(AbsMin.Y, S.Y);
		AbsMax.X = FMath::Max(AbsMax.X, S.X);
		AbsMax.Y = FMath::Max(AbsMax.Y, S.Y);
	}

	const FVector2D AbsSize = AbsMax - AbsMin;
	const float Scale = FMath::Max(LayoutScaleMultiplier, KINDA_SMALL_NUMBER);
	return AbsSize / Scale;
}

// ─── Paint ───────────────────────────────────────────────────────────────────

int32 SCurveConnectorWidget::OnPaint(const FPaintArgs& Args, const FGeometry& AllottedGeometry,
	const FSlateRect& MyCullingRect, FSlateWindowElementList& OutDrawElements,
	int32 LayerId, const FWidgetStyle& InWidgetStyle, bool bParentEnabled) const
{
	FVector2D AbsP0, AbsP1, AbsP2, AbsP3;
	if (!ComputeAbsoluteControlPoints(AbsP0, AbsP1, AbsP2, AbsP3))
	{
		return LayerId;
	}

	const FVector2D P0 = AllottedGeometry.AbsoluteToLocal(AbsP0);
	const FVector2D P1 = AllottedGeometry.AbsoluteToLocal(AbsP1);
	const FVector2D P2 = AllottedGeometry.AbsoluteToLocal(AbsP2);
	const FVector2D P3 = AllottedGeometry.AbsoluteToLocal(AbsP3);

	const int32 Segs = FMath::Max(NumSegments, 2);
	TArray<FVector2D> Points;
	Points.Reserve(Segs + 1);

	for (int32 i = 0; i <= Segs; ++i)
	{
		const float T = static_cast<float>(i) / static_cast<float>(Segs);
		Points.Add(EvaluateCubicBezier(P0, P1, P2, P3, T));
	}

	const ESlateDrawEffect DrawEffects = bParentEnabled ? ESlateDrawEffect::None : ESlateDrawEffect::DisabledEffect;

	FSlateDrawElement::MakeLines(
		OutDrawElements,
		LayerId,
		AllottedGeometry.ToPaintGeometry(),
		Points,
		DrawEffects,
		StrokeColor,
		true,
		StrokeWidth
	);

	return LayerId;
}
