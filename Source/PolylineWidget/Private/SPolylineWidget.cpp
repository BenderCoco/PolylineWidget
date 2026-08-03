#include "SPolylineWidget.h"
#include "Rendering/DrawElements.h"
#include "Styling/CoreStyle.h"
#include "Algo/Reverse.h"

void SPolylineWidget::Construct(const FArguments& InArgs)
{
	Points        = InArgs._Points;
	StrokeColor   = InArgs._StrokeColor;
	StrokeWidth   = InArgs._StrokeWidth;
	FillColor     = InArgs._FillColor;
	bShowVertices = InArgs._bShowVertices;
	VertexRadius  = InArgs._VertexRadius;
	VertexColor   = InArgs._VertexColor;

	RebuildTriangles();
}

void SPolylineWidget::SetPoints(const TArray<FVector2D>& InPoints)
{
	Points = InPoints;
	RebuildTriangles();
}

void SPolylineWidget::SetStrokeColor(const FLinearColor& InColor) { StrokeColor = InColor; }
void SPolylineWidget::SetStrokeWidth(float InWidth)               { StrokeWidth = InWidth; }
void SPolylineWidget::SetFillColor(const FLinearColor& InColor)   { FillColor   = InColor; }
void SPolylineWidget::SetShowVertices(bool bInShow)               { bShowVertices = bInShow; }
void SPolylineWidget::SetVertexRadius(float InRadius)             { VertexRadius = InRadius; }
void SPolylineWidget::SetVertexColor(const FLinearColor& InColor) { VertexColor = InColor; }

FVector2D SPolylineWidget::ComputeDesiredSize(float LayoutScaleMultiplier) const
{
	return FVector2D::ZeroVector;
}

// ─── Circle template ──────────────────────────────────────────────────────

void SPolylineWidget::GetUnitCircleOffsets(TArray<FVector2D>& OutOffsets)
{
	OutOffsets.SetNumUninitialized(CircleSegments);
	for (int32 i = 0; i < CircleSegments; ++i)
	{
		const float Angle = (2.f * UE_PI * i) / CircleSegments;
		OutOffsets[i] = FVector2D(FMath::Cos(Angle), FMath::Sin(Angle));
	}
}

// ─── Ear Clipping helpers ──────────────────────────────────────────────────

float SPolylineWidget::Cross2D(const FVector2D& O, const FVector2D& A, const FVector2D& B)
{
	return (A.X - O.X) * (B.Y - O.Y) - (A.Y - O.Y) * (B.X - O.X);
}

bool SPolylineWidget::PointInTriangle(const FVector2D& P, const FVector2D& A, const FVector2D& B, const FVector2D& C)
{
	const float d1 = Cross2D(P, A, B);
	const float d2 = Cross2D(P, B, C);
	const float d3 = Cross2D(P, C, A);
	const bool bHasNeg = (d1 < 0) || (d2 < 0) || (d3 < 0);
	const bool bHasPos = (d1 > 0) || (d2 > 0) || (d3 > 0);
	return !(bHasNeg && bHasPos);
}

bool SPolylineWidget::EarClipping(const TArray<FVector2D>& Polygon, TArray<int32>& OutIndices)
{
	OutIndices.Reset();
	const int32 N = Polygon.Num();
	if (N < 3) return false;

	TArray<int32> Remaining;
	Remaining.Reserve(N);
	for (int32 i = 0; i < N; ++i) Remaining.Add(i);

	float SignedArea = 0.f;
	for (int32 i = 0; i < N; ++i)
	{
		const FVector2D& A = Polygon[i];
		const FVector2D& B = Polygon[(i + 1) % N];
		SignedArea += (B.X - A.X) * (B.Y + A.Y);
	}
	if (SignedArea > 0.f)
	{
		Algo::Reverse(Remaining);
	}

	int32 Attempts = 0;
	int32 Idx = 0;
	while (Remaining.Num() > 3)
	{
		const int32 Count = Remaining.Num();
		const int32 Prev  = Remaining[(Idx - 1 + Count) % Count];
		const int32 Curr  = Remaining[Idx % Count];
		const int32 Next  = Remaining[(Idx + 1) % Count];

		const FVector2D& A = Polygon[Prev];
		const FVector2D& B = Polygon[Curr];
		const FVector2D& C = Polygon[Next];

		if (Cross2D(A, B, C) >= 0.f)
		{
			bool bIsEar = true;
			for (int32 j = 0; j < Count; ++j)
			{
				const int32 TestIdx = Remaining[j];
				if (TestIdx == Prev || TestIdx == Curr || TestIdx == Next) continue;
				if (PointInTriangle(Polygon[TestIdx], A, B, C))
				{
					bIsEar = false;
					break;
				}
			}

			if (bIsEar)
			{
				OutIndices.Add(Prev);
				OutIndices.Add(Curr);
				OutIndices.Add(Next);
				Remaining.RemoveAt(Idx % Count);
				Attempts = 0;
				continue;
			}
		}

		++Idx;
		++Attempts;
		if (Attempts > Count)
		{
			return false;
		}
	}

	if (Remaining.Num() == 3)
	{
		OutIndices.Add(Remaining[0]);
		OutIndices.Add(Remaining[1]);
		OutIndices.Add(Remaining[2]);
	}

	return true;
}

void SPolylineWidget::RebuildTriangles()
{
	CachedTriangleIndices.Reset();
	if (Points.Num() >= 3)
	{
		EarClipping(Points, CachedTriangleIndices);
	}
}

// ─── OnPaint ───────────────────────────────────────────────────────────────

int32 SPolylineWidget::OnPaint(const FPaintArgs& Args, const FGeometry& AllottedGeometry,
	const FSlateRect& MyCullingRect, FSlateWindowElementList& OutDrawElements,
	int32 LayerId, const FWidgetStyle& InWidgetStyle, bool bParentEnabled) const
{
	if (Points.Num() < 2)
	{
		return LayerId;
	}

	const FVector2D Size = AllottedGeometry.GetLocalSize();
	const ESlateDrawEffect DrawEffects = bParentEnabled ? ESlateDrawEffect::None : ESlateDrawEffect::DisabledEffect;
	const FSlateBrush* WhiteBrush = FCoreStyle::Get().GetBrush("WhiteTexture");

	// ── Fill ──────────────────────────────────────────────────────────────
	if (FillColor.A > 0.f && CachedTriangleIndices.Num() >= 3)
	{
		TArray<FSlateVertex> Verts;
		Verts.Reserve(Points.Num());

		const FColor FillColorSRGB = FillColor.ToFColor(true);

		for (const FVector2D& NormPt : Points)
		{
			const FVector2D LocalPos(NormPt.X * Size.X, NormPt.Y * Size.Y);
			const FVector2D AbsPos = AllottedGeometry.LocalToAbsolute(LocalPos);

			FSlateVertex Vert;
			Vert.Position[0] = AbsPos.X;
			Vert.Position[1] = AbsPos.Y;
			Vert.TexCoords[0] = 0.f;
			Vert.TexCoords[1] = 0.f;
			Vert.TexCoords[2] = 0.f;
			Vert.TexCoords[3] = 0.f;
			Vert.Color = FillColorSRGB;
			Verts.Add(Vert);
		}

		TArray<SlateIndex> Indices;
		Indices.Reserve(CachedTriangleIndices.Num());
		for (int32 I : CachedTriangleIndices)
		{
			Indices.Add(static_cast<SlateIndex>(I));
		}

		FSlateDrawElement::MakeCustomVerts(
			OutDrawElements,
			static_cast<uint32>(LayerId),
			WhiteBrush->GetRenderingResource(),
			Verts,
			Indices,
			nullptr, 0, 0,
			DrawEffects
		);

		++LayerId;
	}

	// ── Stroke ────────────────────────────────────────────────────────────
	if (StrokeWidth > 0.f)
	{
		TArray<FVector2D> PixelPoints;
		PixelPoints.Reserve(Points.Num() + 1);
		for (const FVector2D& NormPt : Points)
		{
			PixelPoints.Add(FVector2D(NormPt.X * Size.X, NormPt.Y * Size.Y));
		}
		const FVector2D FirstPoint = PixelPoints[0];
		PixelPoints.Add(FirstPoint);

		FSlateDrawElement::MakeLines(
			OutDrawElements,
			LayerId,
			AllottedGeometry.ToPaintGeometry(),
			PixelPoints,
			DrawEffects,
			StrokeColor,
			true,
			StrokeWidth
		);
	}

	++LayerId;

	// ── Vertex dots ───────────────────────────────────────────────────────
	if (bShowVertices && VertexRadius > 0.f && VertexColor.A > 0.f)
	{
		TArray<FVector2D> UnitOffsets;
		GetUnitCircleOffsets(UnitOffsets);

		const FColor DotColorSRGB = VertexColor.ToFColor(true);

		// Each dot: 1 center + CircleSegments rim verts = CircleSegments+1 verts, CircleSegments triangles
		const int32 VertsPerDot   = CircleSegments + 1;
		const int32 IndicesPerDot = CircleSegments * 3;

		TArray<FSlateVertex> DotVerts;
		TArray<SlateIndex>   DotIndices;
		DotVerts.Reserve(Points.Num() * VertsPerDot);
		DotIndices.Reserve(Points.Num() * IndicesPerDot);

		for (const FVector2D& NormPt : Points)
		{
			const FVector2D LocalCenter(NormPt.X * Size.X, NormPt.Y * Size.Y);
			const FVector2D AbsCenter = AllottedGeometry.LocalToAbsolute(LocalCenter);

			const int32 BaseIndex = DotVerts.Num();

			// Center vertex
			FSlateVertex CenterVert;
			CenterVert.Position[0] = AbsCenter.X;
			CenterVert.Position[1] = AbsCenter.Y;
			CenterVert.TexCoords[0] = CenterVert.TexCoords[1] = CenterVert.TexCoords[2] = CenterVert.TexCoords[3] = 0.f;
			CenterVert.Color = DotColorSRGB;
			DotVerts.Add(CenterVert);

			// Rim vertices
			for (int32 s = 0; s < CircleSegments; ++s)
			{
				FSlateVertex RimVert;
				RimVert.Position[0] = AbsCenter.X + UnitOffsets[s].X * VertexRadius;
				RimVert.Position[1] = AbsCenter.Y + UnitOffsets[s].Y * VertexRadius;
				RimVert.TexCoords[0] = RimVert.TexCoords[1] = RimVert.TexCoords[2] = RimVert.TexCoords[3] = 0.f;
				RimVert.Color = DotColorSRGB;
				DotVerts.Add(RimVert);
			}

			// Triangle fan indices: (center, rim[i], rim[i+1 % N])
			for (int32 s = 0; s < CircleSegments; ++s)
			{
				DotIndices.Add(static_cast<SlateIndex>(BaseIndex));                              // center
				DotIndices.Add(static_cast<SlateIndex>(BaseIndex + 1 + s));                      // rim[i]
				DotIndices.Add(static_cast<SlateIndex>(BaseIndex + 1 + (s + 1) % CircleSegments)); // rim[i+1]
			}
		}

		FSlateDrawElement::MakeCustomVerts(
			OutDrawElements,
			static_cast<uint32>(LayerId),
			WhiteBrush->GetRenderingResource(),
			DotVerts,
			DotIndices,
			nullptr, 0, 0,
			DrawEffects
		);
	}

	return LayerId;
}
