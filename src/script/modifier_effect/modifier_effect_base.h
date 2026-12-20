#pragma once

#include "database/gsml_data.h"
#include "database/gsml_property.h"
#include "database/ui_defines_base.h"
#include "util/decimillesimal_int.h"
#include "util/number_util.h"
#include "util/string_util.h"

namespace archimedes {

template <typename scope_type>
class modifier_effect_base
{
public:
	modifier_effect_base()
	{
	}

	explicit modifier_effect_base(const decimillesimal_int &value) : value(value)
	{
	}

	explicit modifier_effect_base(const std::string &value) : modifier_effect_base(decimillesimal_int(value))
	{
	}

	virtual ~modifier_effect_base()
	{
	}

	virtual const std::string &get_identifier() const = 0;

	virtual void process_gsml_property(const gsml_property &property)
	{
		throw std::runtime_error(std::format("Invalid property for \"{}\" effect: \"{}\".", this->get_identifier(), property.get_key()));
	}

	virtual void process_gsml_scope(const gsml_data &scope)
	{
		throw std::runtime_error(std::format("Invalid scope for \"{}\" effect: \"{}\".", this->get_identifier(), scope.get_tag()));
	}

	decimillesimal_int get_multiplied_value(const decimillesimal_int &multiplier) const
	{
		return this->value * multiplier;
	}

	const decimillesimal_int &get_value() const
	{
		return this->value;
	}

	virtual void apply(scope_type *scope, const decimillesimal_int &multiplier) const
	{
		Q_UNUSED(scope);
		Q_UNUSED(multiplier);

		throw std::runtime_error(std::format("The non-coroutine application function is not supported for \"{}\" modifier effects.", this->get_identifier()));
	}

	[[nodiscard]] virtual QCoro::Task<void> apply_coro(scope_type *scope, const decimillesimal_int &multiplier) const
	{
		this->apply(scope, multiplier);
		co_return;
	}

	virtual std::string get_base_string(const scope_type *scope) const = 0;

	virtual std::string get_value_string(const scope_type *scope, const decimillesimal_int &value, const size_t indent, const bool ignore_decimals, const std::string &separator) const
	{
		Q_UNUSED(indent);
		Q_UNUSED(separator);

		const std::string number_str = this->get_number_string(value, ignore_decimals);
		const QColor &number_color = this->is_negative(value) ? ui_defines_base::get()->get_red_text_color() : ui_defines_base::get()->get_green_text_color();
		const std::string colored_number_str = string::colored(number_str + (this->is_percent() ? "%" : ""), number_color);

		return std::format("{}: {}", this->get_base_string(scope), colored_number_str);
	}

	virtual std::string get_string(const scope_type *scope, const decimillesimal_int &multiplier, const size_t indent, const bool ignore_decimals, const std::string &separator) const
	{
		const decimillesimal_int multiplied_value = this->get_multiplied_value(multiplier);
		return this->get_value_string(scope, multiplied_value, indent, ignore_decimals, separator);
	}

	virtual std::string get_number_string(const decimillesimal_int &value, const bool ignore_decimals) const
	{
		return ignore_decimals && !this->are_decimals_relevant() ? number::to_signed_string(value.to_int()) : value.to_signed_string();
	}

	virtual bool is_negative(const decimillesimal_int &value) const
	{
		return value < 0;
	}

	virtual bool is_percent() const
	{
		return false;
	}

	virtual bool is_hidden(const scope_type *scope) const
	{
		Q_UNUSED(scope);

		return false;
	}

	virtual bool are_decimals_relevant() const
	{
		return false;
	}

	virtual bool is_mergeable() const
	{
		return true;
	}

protected:
	decimillesimal_int value;
};

}
