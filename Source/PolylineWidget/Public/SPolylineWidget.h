#pragma once

#include "CoreMinimal.h"
#include "Widgets/SLeafWidget.h"

class POLYLINEWIDGET_API SPolylineWidget : public SLeafWidget
{
public:
	static constexpr int32 CircleSegments = 16;

	SLATE_BEGIN_ARGS(SPolylineWidget)
		: _Points()
		, _StrokeColor(FLinearColor::White)
		, _StrokeWidth(2.0f)
		, _FillColor(FLinearColor::Transparent)
		, _bShowVertices(false)
		, _VertexRadius(4.0f)
		, _VertexColor(FLinearColor::White)
	{}
		SLATE_ARGUMENT(TArray<FVector2D>, Points)
		SLATE_ARGUMENT(FLinearColor, StrokeColor)
		SLATE_ARGUMENT(float, StrokeWidth)
		SLATE_ARGUMENT(FLinearColor, FillColor)
		SLATE_ARGUMENT(bool, bShowVertices)
		SLATE_ARGUMENT(float, VertexRadius)
		SLATE_ARGUMENT(FLinearColor, VertexColor)
	SLATE_END_ARGS()

	void Construct(const FArguments& InArgs);

	void SetPoints(const TArray<FVector2D>& InPoints);
	void SetStrokeColor(const FLinearColor& InColor);
	void SetStrokeWidth(float InWidth);
	void SetFillColor(const FLinearColor& InColor);
	void SetShowVertices(bool bInShow);
	void SetVertexRadius(float InRadius);
	void SetVertexColor(const FLinearColor& InColor);

	virtual int32 OnPaint(const FPaintArgs& Args, const FGeometry& AllottedGeometry,
		const FSlateRect& MyCullingRect, FSlateWindowElementList& OutDrawElements,
		int32 LayerId, const FWidgetStyle& InWidgetStyle, bool bParentEnabled) const override;

	virtual FVector2D ComputeDesiredSize(float LayoutScaleMultiplier) const override;

private:
	static bool EarClipping(const TArray<FVector2D>& Polygon, TArray<int32>& OutIndices);
	static float Cross2D(const FVector2D& O, const FVector2D& A, const FVector2D& B);
	static bool PointInTriangle(const FVector2D& P, const FVector2D& A, const FVector2D& B, const FVector2D& C);
	static void GetUnitCircleOffsets(TArray<FVector2D>& OutOffsets);
	void RebuildTriangles();

	TArray<FVector2D> Points;
	FLinearColor StrokeColor;
	float StrokeWidth;
	FLinearColor FillColor;
	bool bShowVertices;
	float VertexRadius;
	FLinearColor VertexColor;

	TArray<int32> CachedTriangleIndices;
};
