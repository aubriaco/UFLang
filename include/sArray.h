
/*

	UFL: Ubriaco's Functional Language
	Author: Alessandro Ubriaco

	Special Thanks:
	I would like to thank Nikolaus Gebhardt for his excellently commented irrarray.h,
	which I was able to learn from to write this file.
*/


#ifndef __SARRAY_INCLUDED__
#define __SARRAY_INCLUDED__


	template <class T>
	class array
	{
	protected:
		T* Data;
		unsigned int Used;
		unsigned int Allocated;
	public:
		array() : Data(0), Allocated(0), Used(0) { }

		virtual void push_back(const T & element)
		{
			if(Used + 1 > Allocated)
			{
				T elmt;
				elmt = element;
				reallocate(Used*2+1);
				Data[Used++] = elmt;
				return;
			}

			Data[Used++] = element;
		}

		virtual void add(const T & element)
		{
			push_back(element);
		}

		virtual void remove(unsigned int index)
		{
			for (unsigned int n = index + 1;n < Used;n++)
				Data[n - 1] = Data[n];
			Used--;
		}

		virtual void erase(unsigned int index)
		{
			remove(index);
		}

		virtual void reallocate(unsigned int size)
		{
			T* old = Data;

			Data = new T[size];
			Allocated = size;
			
			signed int end = Used < size ? Used : size;
			for (signed int n=0; n < end; n++)
				Data[n] = old[n];

			if (Allocated < Used)
				Used = Allocated;
			
			delete[] old;
		}

		virtual void clear()
		{
			delete[] Data;
			Data		= 0;
			Used		= 0;
			Allocated	= 0;
		}

		virtual T* data()
		{
			return Data;
		}

		virtual unsigned int size()
		{
			return Used;
		}

		T& operator [] (unsigned int index)
		{
			return Data[index];
		}

		void operator += (const T & element)
		{
			add(element);
		}

		void operator -- ()
		{
			remove(Used-1);
		}
	};

#endif
