#pragma once

#include "Error.h"

#include <exception>
#include <optional>
#include <type_traits>
#include <utility>
#include <variant>

namespace wow::core
{
	template<typename T>
	class [[nodiscard]] Result
	{
	public:

		static_assert(
			!std::is_same_v<std::remove_cv_t<T>, Error>,
			"Result<Error> is not supported."
			);

		static Result success(T value)
		{
			return Result(std::move(value));
		}

		static Result failure(Error error)
		{
			return Result(std::move(error));
		}

		[[nodiscard]]
		bool hasValue() const noexcept
		{
			return std::holds_alternative<T>(m_data);
		}

		explicit operator bool() const noexcept
		{
			return hasValue();
		}

		T& value()&
		{
			auto* value = std::get_if<T>(&m_data);

			if (!value)
			{
				std::terminate();
			}

			return *value;
		}

		const T& value() const&
		{
			const auto* value = std::get_if<T>(&m_data);

			if (!value)
			{
				std::terminate();
			}

			return *value;
		}

		T&& value()&&
		{
			return std::move(this->value());
		}

		const Error& error() const&
		{
			const auto* error = std::get_if<Error>(&m_data);

			if (!error)
			{
				std::terminate();
			}

			return *error;
		}

		Error&& error()&&
		{
			auto* error = std::get_if<Error>(&m_data);

			if (!error) std::terminate();
			return std::move(*error);
		}

	private:
		explicit Result(T&& value) : m_data(std::move(value))
		{
		}

		explicit Result(Error&& error) : m_data(std::move(error))
		{
		}

		std::variant<T, Error> m_data;
	};

	template<>
	class [[nodiscard]] Result<void>
	{
	public:

		static Result success()
		{
			return Result();
		}

		static Result failure(Error error)
		{
			return Result(std::move(error));
		}

		[[nodiscard]]
		bool hasValue() const noexcept
		{
			return !m_error.has_value();
		}

		explicit operator bool() const noexcept
		{
			return hasValue();
		}

		const Error& error() const&
		{
			if (!m_error.has_value())
			{
				std::terminate();
			}

			return *m_error;
		}

		Error&& error()&&
		{
			if (!m_error.has_value())
			{
				std::terminate();
			}

			return std::move(*m_error);
		}

	private:

		Result() = default;

		explicit Result(Error&& error) : m_error(std::move(error))
		{
		}

		std::optional<Error> m_error;
	};
}