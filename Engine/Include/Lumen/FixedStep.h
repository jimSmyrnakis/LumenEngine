#pragma once

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <stdexcept>

namespace Lumen
{

	struct StepResult
	{
		uint32_t Steps = 0;
		double Alpha = 0.0;
		double DroppedSeconds = 0.0;
	};

	class FixedStep
	{
	public:
		explicit FixedStep(double interval = 1.0 / 60.0, uint32_t maxSteps = 8)
			: m_Interval(interval), m_MaxSteps(maxSteps)
		{
			if (!std::isfinite(interval) || interval < 0.000001 || interval > 1.0 || maxSteps == 0 || maxSteps > 1000)
				throw std::invalid_argument("Invalid fixed-step configuration");
		}

		StepResult Advance(double elapsed)
		{
			if (!std::isfinite(elapsed) || elapsed < 0.0)
				throw std::invalid_argument("Elapsed time must be finite and nonnegative");
			const double maximum = m_Interval * m_MaxSteps;
			StepResult result;
			result.DroppedSeconds = std::max(0.0, elapsed - maximum);
			m_Accumulator += std::min(elapsed, maximum);
			// Compensate for subtraction rounding at an exact step boundary.
			const double available = std::floor(m_Accumulator / m_Interval + 1e-12);
			result.Steps = static_cast<uint32_t>(std::min(available, static_cast<double>(m_MaxSteps)));
			m_Accumulator = std::max(0.0, m_Accumulator - result.Steps * m_Interval);
			result.Alpha = m_Accumulator / m_Interval;
			return result;
		}

	private:
		double m_Interval;
		uint32_t m_MaxSteps;
		double m_Accumulator = 0.0;
	};

} // namespace Lumen
