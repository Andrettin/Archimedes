#pragma once

#include "database/gsml_data_visitor.h"
#include "database/gsml_element_visitor.h"
#include "database/gsml_property.h"
#include "database/gsml_property_visitor.h"
#include "util/type_traits.h"

namespace archimedes {

class geocoordinate;
class gsml_parser;

template <int N>
class fractional_int;

using centesimal_int = fractional_int<2>;
using decimillesimal_int = fractional_int<4>;

namespace string {
	template <typename enum_type>
	enum_type to_enum(const std::string &str);
}

//grand strategy markup language data
class gsml_data final
{
public:
	static gsml_data from_point(const QPoint &point, const std::string &tag = std::string());
	static gsml_data from_size(const QSize &point, const std::string &tag = std::string());
	static gsml_data from_rect(const QRect &rect, const std::string &tag = std::string());

	template <typename container_type>
	static gsml_data from_container(const container_type &container, std::string &&tag)
	{
		using data_type = std::remove_const_t<std::remove_pointer_t<typename container_type::value_type>>;

		gsml_data data(std::move(tag));
		for (const data_type *value : container) {
			data.add_value(value->get_identifier());
		}
		return data;
	}

	template <typename map_type>
	static gsml_data from_map(const map_type &map, std::string &&tag)
	{
		gsml_data data(std::move(tag));

		for (const auto &[key, value] : map) {
			std::string key_str;
			std::string value_str;

			if constexpr (std::is_base_of_v<data_entry, std::remove_const_t<std::remove_pointer_t<typename map_type::key_type>>>) {
				key_str = key != nullptr ? key->get_identifier() : "none";
			} else if constexpr (std::is_enum_v<typename map_type::key_type>) {
				key_str = std::string(magic_enum::enum_name(key));
			} else if constexpr (std::is_integral_v<typename map_type::key_type>) {
				key_str = std::to_string(key);
			} else if constexpr (std::is_same_v<typename map_type::key_type, centesimal_int> || std::is_same_v<typename map_type::key_type, decimillesimal_int>) {
				key_str = key.to_string();
			} else if constexpr (std::is_same_v<typename map_type::key_type, std::string>) {
				key_str = key;
			} else {
				static_assert(false);
			}

			if constexpr (std::is_base_of_v<data_entry, std::remove_const_t<std::remove_pointer_t<typename map_type::mapped_type>>>) {
				value_str = value != nullptr ? value->get_identifier() : "none";
			} else if constexpr (std::is_enum_v<typename map_type::mapped_type>) {
				value_str = std::string(magic_enum::enum_name(value));
			} else if constexpr (std::is_integral_v<typename map_type::mapped_type>) {
				value_str = std::to_string(value);
			} else if constexpr (std::is_same_v<typename map_type::mapped_type, centesimal_int> || std::is_same_v<typename map_type::mapped_type, decimillesimal_int>) {
				value_str = value.to_string();
			} else if constexpr (is_specialization_of_v<typename map_type::mapped_type, std::map>) {
				data.add_child(gsml_data::from_map(value, std::move(key_str)));
				continue;
			} else {
				static_assert(false);
			}

			data.add_property(std::move(key_str), std::move(value_str));
		}

		return data;
	}

	template <typename key_type>
	static key_type key_string_to_key(const std::string &key_str)
	{
		if constexpr (std::is_base_of_v<data_type_base, std::remove_const_t<std::remove_pointer_t<key_type>>>) {
			return std::remove_const_t<std::remove_pointer_t<key_type>>::get(key_str);
		} else if constexpr (std::is_enum_v<key_type>) {
			return string::to_enum<key_type>(key_str);
		} else if constexpr (std::is_same_v<key_type, int>) {
			return std::stoi(key_str);
		} else if constexpr (std::is_same_v<key_type, int64_t>) {
			return std::stoll(key_str);
		} else if constexpr (std::is_same_v<key_type, centesimal_int> || std::is_same_v<key_type, decimillesimal_int>) {
			return key_type(key_str);
		} else if constexpr (std::is_same_v<key_type, std::string>) {
			return key_str;
		} else {
			static_assert(false);
		}
	}

	explicit gsml_data(std::string &&tag = std::string());

	explicit gsml_data(std::string &&tag, const gsml_operator scope_operator)
		: tag(std::move(tag)), scope_operator(scope_operator)
	{
	}

	explicit gsml_data(const std::string &tag) : gsml_data(std::string(tag))
	{
	}

	explicit gsml_data(const std::string_view tag) : gsml_data(std::string(tag))
	{
	}

	explicit gsml_data(const char *tag) : gsml_data(std::string_view(tag))
	{
	}

	explicit gsml_data(const std::string &tag, const gsml_operator scope_operator)
		: gsml_data(std::string(tag), scope_operator)
	{
	}

	const std::string &get_tag() const
	{
		return this->tag;
	}

	void set_tag(const std::string &tag)
	{
		this->tag = tag;
	}

	gsml_operator get_operator() const
	{
		return this->scope_operator;
	}

	const gsml_data *get_parent() const
	{
		return this->parent;
	}

	bool has_children() const;
	int get_children_count() const;
	const gsml_data &get_child(const std::string &tag) const;
	gsml_data &get_child(const std::string &tag);
	bool has_child(const std::string &tag) const;
	gsml_data &add_child(gsml_data &&child);
	gsml_data &add_child(std::string &&tag, gsml_data &&child);
	gsml_data &add_child();
	gsml_data &add_child(std::string &&tag, const gsml_operator gsml_operator);
	void remove_child(const std::string &tag);

	template <typename function_type>
	void for_each_child(const function_type &function) const
	{
		const gsml_data_visitor visitor(function);
		for (const auto &element : this->get_elements()) {
			std::visit(visitor, element);
		}
	}

	std::vector<const gsml_property *> try_get_properties(const std::string &key) const;
	const std::string &get_property_value(const std::string &key) const;
	void add_property(gsml_property &&property);
	void add_property(const std::string &key, const std::string &value);
	void add_property(std::string &&key, const gsml_operator gsml_operator, std::string &&value);

	template <typename function_type>
	void for_each_property(const function_type &function) const
	{
		const gsml_property_visitor visitor(function);
		for (const auto &element : this->get_elements()) {
			std::visit(visitor, element);
		}
	}

	void clear_properties();

	const std::vector<std::string> &get_values() const
	{
		return this->values;
	}

	void add_value(const std::string &value)
	{
		this->values.push_back(value);
	}

	void add_value(std::string &&value)
	{
		this->values.push_back(std::move(value));
	}

	bool is_empty() const
	{
		return this->get_elements().empty() && this->get_values().empty();
	}

	const std::vector<std::variant<gsml_property, gsml_data>> &get_elements() const
	{
		return this->elements;
	}

	template <typename property_function_type, typename data_function_type>
	void for_each_element(const property_function_type &property_function, const data_function_type &data_function) const
	{
		const gsml_element_visitor visitor(property_function, data_function);
		for (const auto &element : this->get_elements()) {
			std::visit(visitor, element);
		}
	}

	template <typename T>
	void process(T *instance) const
	{
		this->for_each_element([instance](const gsml_property &property) {
			instance->process_gsml_property(property);
		}, [instance](const gsml_data &scope) {
			instance->process_gsml_scope(scope);
		});
	}

	QColor to_color() const;
	QPoint to_point() const;
	QPointF to_pointf() const;
	QSize to_size() const;
	geocoordinate to_geocoordinate() const;
	QRect to_rect() const;

	template <typename set_type>
	void to_set(set_type &set) const
	{
		for (const std::string &value : this->get_values()) {
			if constexpr (std::is_enum_v<typename set_type::value_type>) {
				set.insert(string::to_enum<typename set_type::value_type>(value));
			} else {
				using data_type = std::remove_const_t<std::remove_pointer_t<typename set_type::value_type>>;
				set.insert(data_type::get(value));
			}
		}
	}

	template <typename vector_type>
	void to_vector(vector_type &vector) const
	{
		for (const std::string &value : this->get_values()) {
			if constexpr (std::is_enum_v<typename vector_type::value_type>) {
				vector.push_back(string::to_enum<typename vector_type::value_type>(value));
			} else {
				using data_type = std::remove_const_t<std::remove_pointer_t<typename vector_type::value_type>>;
				vector.push_back(data_type::get(value));
			}
		}
	}

	template <typename map_type>
	void to_map(map_type &map) const
	{
		this->for_each_element([&map](const gsml_property &property) {
			const std::string &key_str = property.get_key();
			const std::string &value_str = property.get_value();

			typename map_type::key_type key = gsml_data::key_string_to_key<typename map_type::key_type>(key_str);
			typename map_type::mapped_type value;

			if constexpr (std::is_base_of_v<data_type_base, std::remove_const_t<std::remove_pointer_t<typename map_type::mapped_type>>>) {
				value = std::remove_const_t<std::remove_pointer_t<typename map_type::mapped_type>>::get(value_str);
			} else if constexpr (std::is_enum_v<typename map_type::mapped_type>) {
				value = string::to_enum<typename map_type::mapped_type>(value_str);
			} else if constexpr (std::is_same_v<typename map_type::mapped_type, int>) {
				value = std::stoi(value_str);
			} else if constexpr (std::is_same_v<typename map_type::mapped_type, int64_t>) {
				value = std::stoll(value_str);
			} else if constexpr (std::is_same_v<typename map_type::mapped_type, centesimal_int> || std::is_same_v<typename map_type::mapped_type, decimillesimal_int>) {
				value = typename map_type::mapped_type(value_str);
			} else if constexpr (is_specialization_of_v<typename map_type::mapped_type, std::map>) {
				throw std::runtime_error("GSML data representing a map of maps should not have any properties.");
			} else {
				static_assert(false);
			}

			map[std::move(key)] = std::move(value);
		}, [&map](const gsml_data &child_data) {
			typename map_type::key_type key = gsml_data::key_string_to_key<typename map_type::key_type>(child_data.get_tag());
			typename map_type::mapped_type value{};

			if constexpr (is_specialization_of_v<typename map_type::mapped_type, std::map>) {
				child_data.to_map(value);
			} else {
				throw std::runtime_error("gsml_data::to_map() only supports GSML child data representing submaps.");
			}

			map[std::move(key)] = std::move(value);
		});
	}

	void print_to_file(const std::filesystem::path &filepath) const;
	void print_to_dir(const std::filesystem::path &directory) const;
	std::string print_to_string() const;
	void print(std::ostream &ostream, const size_t indentation, const bool new_line) const;
	void print_components(std::ostream &ostream, const size_t indentation = 0) const;

private:
	bool is_minor() const
	{
		//get whether this is minor GSML data, e.g. just containing a few simple values
		return this->get_tag().empty() && this->get_elements().empty() && this->get_values().size() < 5;
	}

private:
	std::string tag;
	gsml_operator scope_operator;
	gsml_data *parent = nullptr;
	std::vector<std::string> values; //values directly attached to the GSML data scope, used for e.g. name arrays
	std::vector<std::variant<gsml_property, gsml_data>> elements;

	friend gsml_parser;
};

}
