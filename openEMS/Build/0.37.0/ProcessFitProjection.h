// SPDX-License-Identifier: GPL-3.0-or-later
// OpenTwin extension for openEMS 0.37.0. Cartesian, real transverse modes.
#pragma once

#include "Common/processintegral.h"
#include "Common/operator_base.h"
#include "CSModeData.h"
#include <algorithm>

class ProcessFitProjection final : public ProcessIntegral
{
public:
	ProcessFitProjection(Engine_Interface_Base* engine, bool magnetic, const std::string& profile)
		: ProcessIntegral(engine), m_magnetic(magnetic), m_profile(profile) {}

	std::string GetProcessingName() const override
	{
		return m_magnetic ? "FIT E_mode x H" : "FIT E x H_mode";
	}

	std::string GetIntegralName(int) const override { return "cross_projection"; }

	void InitProcess() override
	{
		if (!Enabled) return;
		m_edges.clear();
		int normal = -1;
		unsigned int dimensions = 0;
		for (int n = 0; n < 3; ++n)
		{
			if (start[n] > stop[n]) std::swap(start[n], stop[n]);
			if (start[n] == stop[n]) normal = n;
			else ++dimensions;
		}
		if (!m_Eng_Interface || m_Mesh_Type != CARTESIAN_MESH || dimensions != 2 ||
			start[normal] == 0 || start[normal] + 1 >= Op->GetNumberOfLines(normal))
			return Disable("expected an interior Cartesian plane");

		CSModeData mode;
		if (m_profile.empty() || !mode.ReadFromHDF5(m_profile))
			return Disable("cannot read the complementary field profile");

		m_Eng_Interface->SetInterpolationType(Engine_Interface_Base::NO_INTERPOLATION);
		m_normal = normal;
		const int u = (normal + 1) % 3, v = (normal + 2) % 3;
		// Pair a primal edge along a with the crossing dual edge along b.
		// The perimeter has no complete dual edge. Include every primal
		// interval along a, including the first and last (e.g. TE10).
		for (int a : {u, v})
		{
			const int b = a == u ? v : u;
			unsigned int pos[3] = {};
			pos[normal] = start[normal];
			for (pos[a] = start[a]; pos[a] < stop[a]; ++pos[a])
			for (pos[b] = start[b] + 1; pos[b] < stop[b]; ++pos[b])
			{
				const auto field = mode.LinInterp2(Op->GetDiscLine(u, pos[u], a == u),
				                                  Op->GetDiscLine(v, pos[v], a == v));
				const double area = Op->GetEdgeLength(a, pos) * Op->GetEdgeLength(b, pos, true);
				const double weight = (a == u ? 0.5 : -0.5) * area *
					field[m_magnetic ? a == v : b == v];
				if (!std::isfinite(weight)) return Disable("invalid mode weight");
				if (weight != 0.)
					m_edges.push_back({{pos[0], pos[1], pos[2]}, m_magnetic ? b : a, weight});
			}
		}
		if (m_edges.empty()) return Disable("empty mode profile");
		ProcessIntegral::InitProcess();
	}

	double CalcIntegral() override
	{
		double sum = 0.;
		double field[3];
		for (const auto& edge : m_edges)
		{
			if (!m_magnetic)
			{
				m_Eng_Interface->GetEField(edge.pos, field);
				sum += edge.weight * field[edge.component];
				continue;
			}
			// Only the propagation coordinate is staggered between planes.
			// The port postprocessor corrects both half-cell phases.
			unsigned int left[] = {edge.pos[0], edge.pos[1], edge.pos[2]};
			--left[m_normal];
			m_Eng_Interface->GetHField(left, field);
			const double first = field[edge.component];
			m_Eng_Interface->GetHField(edge.pos, field);
			sum += edge.weight * 0.5 * (first + field[edge.component]);
		}
		return sum;
	}

private:
	void Disable(const char* message)
	{
		std::cerr << "FIT projection " << m_Name << ": " << message << " (" << m_profile << ")" << std::endl;
		SetEnable(false);
	}

	struct Edge
	{
		unsigned int pos[3];
		int component;
		double weight;
	};
	bool m_magnetic;
	std::string m_profile;
	int m_normal = 0;
	std::vector<Edge> m_edges;
};
