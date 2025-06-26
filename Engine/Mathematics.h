#pragma once
#include <cmath>
#include <concepts>

namespace Weave
{
	namespace Mathematics
	{
		template <typename T>
		concept Numeric = std::is_arithmetic_v<T>;

        template <typename T>
        concept FloatingPoint = std::is_floating_point_v<T>;

		const double pi = 3.1415926535897932384;

		template<Numeric T = float>
		struct Vector2
		{
		public:
			T x;
			T y;

            Vector2(T x, T y)
            {
                this->x = x;
                this->y = y;
            }

            Vector2()
            {
                this->x = (T)0;
                this->y = (T)0;
            }

            template<Numeric CastType>
            operator Vector2<CastType>() const
            {
                return Vector2<CastType>(static_cast<CastType>(this->x), static_cast<CastType>(this->y));
            }

            float GetMagnitude()
            {
                return (float)std::sqrt(std::pow(this->x, 2) + std::pow(this->y, 2));
            }

            Vector2<float> GetUnitVector()
            {
                return *this / this->GetMagnitude();
            }

            template<Numeric ArgType>
            Vector2<T>& operator *=(ArgType operand)
            {
                this->x *= operand;
                this->y *= operand;

                return *this;
            }

            template<Numeric ArgType>
            Vector2<T> operator *(ArgType operand)
            {
                return Vector2(static_cast<T>(this->x * operand), static_cast<T>(this->y * operand));
            }

            template<Numeric ArgType>
            Vector2<T>& operator *=(Vector2<ArgType> operand)
            {
                this->x *= operand.x;
                this->y *= operand.y;

                return *this;
            }

            template<Numeric ArgType>
            Vector2<T> operator *(Vector2<ArgType> operand)
            {
                return Vector2(static_cast<T>(this->x * operand.x), static_cast<T>(this->y * operand.y));
            }

            template<Numeric ArgType>
            Vector2<T>& operator /=(ArgType operand)
            {
                this->x /= operand;
                this->y /= operand;

                return *this;
            }

            template<Numeric ArgType>
            Vector2<T> operator /(ArgType operand)
            {
                return Vector2(static_cast<T>(this->x / operand), static_cast<T>(this->y / operand));
            }

            template<Numeric ArgType>
            Vector2<T>& operator /=(Vector2<ArgType> operand)
            {
                this->x /= operand.x;
                this->y /= operand.y;

                return *this;
            }

            template<Numeric ArgType>
            Vector2<T> operator /(Vector2<ArgType> operand)
            {
                return Vector2(static_cast<T>(this->x / operand.x), static_cast<T>(this->y / operand.y));
            }

            template<Numeric ArgType>
            Vector2<T>& operator +=(Vector2<ArgType> operand)
            {
                this->x += operand.x;
                this->y += operand.y;

                return *this;
            }

            template<Numeric ArgType>
            Vector2<T> operator +(Vector2<ArgType> operand)
            {
                return Vector2(static_cast<T>(this->x + operand.x), static_cast<T>(this->y + operand.y));
            }

            template<Numeric ArgType>
            Vector2<T>& operator -=(Vector2<ArgType> operand)
            {
                this->x -= operand.x;
                this->y -= operand.y;

                return *this;
            }

            template<Numeric ArgType>
            Vector2<T> operator -(Vector2<ArgType> operand)
            {
                return Vector2(static_cast<T>(this->x - operand.x), static_cast<T>(this->y - operand.y));
            }

            template<Numeric T1, Numeric T2>
            static float Angle(Vector2<T1> vectorA, Vector2<T2> vectorB)
            {
                return std::acos(Vector2::Dot(vectorA, vectorB) / (vectorA.GetMagnitude() * vectorB.GetMagnitude()));
            }

            template<Numeric T1, Numeric T2>
            static float Dot(Vector2<T1> vectorA, Vector2<T2> vectorB)
            {
                Vector2 unitA = vectorA.GetUnitVector();
                Vector2 unitB = vectorB.GetUnitVector();

                return unitA.x * unitB.x + unitA.y * unitB.y;
            }
		};

        template<FloatingPoint ValueType>
        ValueType RadiansToDegrees(ValueType radians)
        {
            return radians * 180 / static_cast<ValueType>(pi);
        }

        template<FloatingPoint ValueType>
        ValueType DegreesToRadians(ValueType degrees)
        {
            return degrees * static_cast<ValueType>(pi) / 180;
        }

		template<Numeric ArgType, FloatingPoint TimeType>
        ArgType Lerp(ArgType a, ArgType b, TimeType t)
		{
			return static_cast<ArgType>(a * (static_cast<TimeType>(1) - t) + (b * t));
		}

        template<Numeric ArgType, FloatingPoint TimeType>
        Vector2<ArgType> Lerp(Vector2<ArgType> a, Vector2<ArgType> b, TimeType t)
        {
            return static_cast<Vector2<ArgType>>(a * (static_cast<TimeType>(1) - t) + (b * t));
        }

		template<Numeric ValueType>
		ValueType Clamp(ValueType value, ValueType min, ValueType max)
		{
			return std::max(min, std::min(value, max));
		}
	}
}