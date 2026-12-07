#pragma once

#include "Event.h"

namespace BHive
{
	class BHIVE_API WindowCloseEvent : public Event
	{
		EVENT(WindowCloseEvent, EventCategoryApplication)

	public:
		WindowCloseEvent() = default;
	};

	class BHIVE_API WindowResizeEvent : public Event
	{

		EVENT(WindowResizeEvent, EventCategoryApplication)

	public:
		WindowResizeEvent(unsigned x, unsigned y)
			: x(x),
			  y(y)
		{
		}

		unsigned x = 0;
		unsigned y = 0;
	};

	class BHIVE_API WindowDropEvent : public Event
	{

		EVENT(WindowDropEvent, EventCategoryApplication)

	public:
		WindowDropEvent(int count, const char **paths)
			: Count(count),
			  Paths(paths)
		{
		}

		int Count = 0;
		const char **Paths = nullptr;
	};
} // namespace BHive