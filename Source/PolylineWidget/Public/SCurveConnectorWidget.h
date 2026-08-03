#pragma once

#include "CoreMinimal.h"
#include "Widgets/SLeafWidget.h"

class UWidget;
class UCurveConnectorWidget;

class POLYLINEWIDGET_API SCurveConnectorWidget : public SLeafWidget
{
public:
	SLATE_BEGIN_ARGS(SCurveConnectorWidget)
		: _SourceWidget(nullptr)
		, _TargetWidget(nullptr)
		, _StrokeColor(FLinearColor::White)
		, _StrokeWidth(2.0f)
		, _NumSegments(24)
		, _TangentStrength(0.5f)
		, _MinTangent(30.0f)
		, _OwningUMGWidget(nullptr)
	{}
		SLATE_ARGUMENT(TWeakObjectPtr<UWidget>, SourceWidget)
		SLATE_ARGUMENT(TWeakObjectPtr<UWidget>, TargetWidget)
		SLATE_ARGUMENT(FLinearColor, StrokeColor)
		SLATE_ARGUMENT(float, StrokeWidth)
		SLATE_ARGUMENT(int32, NumSegments)
		SLATE_ARGUMENT(float, TangentStrength)
		SLATE_ARGUMENT(float, MinTangent)
		SLATE_ARGUMENT(TWeakObjectPtr<UCurveConnectorWidget>, OwningUMGWidget)
	SLATE_END_ARGS()

	void Construct(const FArguments& InArgs);

	void SetSourceWidget(TWeakObjectPtr<UWidget> InWidget);
	void SetTargetWidget(TWeakObjectPtr<UWidget> InWidget);
	void SetStrokeColor(const FLinearColor& InColor);
	void SetStrokeWidth(float InWidth);
	void SetNumSegments(int32 InSegments);
	void SetTangentStrength(float InStrength);
	void SetMinTangent(float InMin);
	void SetOwningUMGWidget(TWeakObjectPtr<UCurveConnectorWidget> InOwner);

	virtual void Tick(const FGeometry& AllottedGeometry, const double InCurrentTime, const float InDeltaTime) override;

	virtual int32 OnPaint(const FPaintArgs& Args, const FGeometry& AllottedGeometry,
		const FSlateRect& MyCullingRect, FSlateWindowElementList& OutDrawElements,
		int32 LayerId, const FWidgetStyle& InWidgetStyle, bool bParentEnabled) const override;

	virtual FVector2D ComputeDesiredSize(float LayoutScaleMultiplier) const override;

	virtual bool ComputeVolatility() const override { return true; }

	bool ComputeAbsoluteCurveBounds(FVector2D& OutAbsMin, FVector2D& OutAbsMax) const;
	bool ComputeAbsoluteEndpoints(FVector2D& OutAbsP0, FVector2D& OutAbsP3) const;

private:
	static FVector2D EvaluateCubicBezier(const FVector2D& P0, const FVector2D& P1,
		const FVector2D& P2, const FVector2D& P3, float T);

	bool ComputeAbsoluteControlPoints(FVector2D& OutP0, FVector2D& OutP1,
		FVector2D& OutP2, FVector2D& OutP3) const;

	bool SampleCurve(TArray<FVector2D>& OutAbsSamples, FVector2D& OutAbsMin, FVector2D& OutAbsMax) const;

	TWeakObjectPtr<UWidget> SourceWidget;
	TWeakObjectPtr<UWidget> TargetWidget;
	FLinearColor StrokeColor;
	float StrokeWidth;
	int32 NumSegments;
	float TangentStrength;
	float MinTangent;
	TWeakObjectPtr<UCurveConnectorWidget> OwningUMGWidget;
};
