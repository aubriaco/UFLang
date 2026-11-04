
/*

	UFL: Ubriaco's Functional Language
	Author: Alessandro Ubriaco

*/

#include "CTreeNode.h"



CVariable* CTreeNode::getArgumentByIndex(unsigned int index)
{
	if(index < Arguments.size())
	{
		CVariable* var = Arguments[index];
		if(var->Type == EVT_UNKNOWN)
			return getVariableById(var->ID);
		else if(var->Type == EVT_ARG)
			return getArgumentByIndex(var->ID);
		else
			return var;
	}
	else
		return 0;
}

CVariable* CTreeNode::getVariableById(unsigned int id)
{
	for(unsigned int n = 0; n < Variables.size();n++)
	{
		if(Variables[n]->ID == id)
			return Variables[n];
	}
	if(Parent)
		return Parent->getVariableById(id);
	return 0;
}
