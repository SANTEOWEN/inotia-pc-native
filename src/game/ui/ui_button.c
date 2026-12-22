/* UI_BUTTON_GRAPH_*, UI_BUTTON_NODE_*: arrow key navigation between buttons. */
#include "game/sgl/sgl.h"
#include "game/ui/touch.h"
#include "game/ui/ui.h"
#include "game/ui/ui_extern.h"

static void Graph_Select(UI_BUTTON_GRAPH *pGraph, UI_BUTTON_NODE *pNode)
{
    if (pNode == NULL)
        return;
    if (pGraph->fpOnDeselect != NULL)
        pGraph->fpOnDeselect(pGraph->pCurrent);
    pGraph->pCurrent = pNode;
    if (pGraph->fpOnSelect != NULL)
        pGraph->fpOnSelect(pNode);
}

/* 0x1efda0 size 96 */
void UI_BUTTON_GRAPH_MoveLeft(UI_BUTTON_GRAPH *pGraph)
{
    if (pGraph != NULL && pGraph->pCurrent != NULL)
        Graph_Select(pGraph, pGraph->pCurrent->pLeft);
}

/* 0x1efe00 size 96 */
void UI_BUTTON_GRAPH_MoveRight(UI_BUTTON_GRAPH *pGraph)
{
    if (pGraph != NULL && pGraph->pCurrent != NULL)
        Graph_Select(pGraph, pGraph->pCurrent->pRight);
}

/* 0x1efe60 size 96 */
void UI_BUTTON_GRAPH_MoveUp(UI_BUTTON_GRAPH *pGraph)
{
    if (pGraph != NULL && pGraph->pCurrent != NULL)
        Graph_Select(pGraph, pGraph->pCurrent->pUp);
}

/* 0x1efec0 size 96 */
void UI_BUTTON_GRAPH_MoveDown(UI_BUTTON_GRAPH *pGraph)
{
    if (pGraph != NULL && pGraph->pCurrent != NULL)
        Graph_Select(pGraph, pGraph->pCurrent->pDown);
}

static int Node_GetCenter(const UI_BUTTON_NODE *pNode, int *pnX, int *pnY)
{
    UIRECT rect;

    if (pNode == NULL || pNode->pControl == NULL)
        return 0;
    rect = ControlObject_GetAbsoluteRect(pNode->pControl);
    *pnX = (int)(rect.nX + (rect.nW >> 1));
    *pnY = (int)(rect.nY + (rect.nH >> 1));
    return 1;
}

/* 0x1eff20 size 188 */
void UI_BUTTON_GRAPH_PressSelectedObject(const UI_BUTTON_GRAPH *pGraph)
{
    if (pGraph != NULL)
        UI_BUTTON_NODE_PressNode(pGraph->pCurrent);
}

/* 0x1effdc size 180 */
void UI_BUTTON_NODE_PressNode(const UI_BUTTON_NODE *pNode)
{
    int x, y;

    if (Node_GetCenter(pNode, &x, &y))
        SimulateTouchPress(x, y);
}

/* 0x1f0090 size 180 */
void UI_BUTTON_GRAPH_ReleaseSelectedObject(const UI_BUTTON_GRAPH *pGraph)
{
    if (pGraph != NULL)
        UI_BUTTON_NODE_ReleaseNode(pGraph->pCurrent);
}

/* 0x1f0144 size 172 */
void UI_BUTTON_NODE_ReleaseNode(const UI_BUTTON_NODE *pNode)
{
    int x, y;

    if (Node_GetCenter(pNode, &x, &y))
        SimulateTouchRelease(x, y);
}

/* 0x1f01f0 size 180 */
void UI_BUTTON_GRAPH_MoveSelectedObject(const UI_BUTTON_GRAPH *pGraph)
{
    if (pGraph != NULL)
        UI_BUTTON_NODE_MoveNode(pGraph->pCurrent);
}

/* 0x1f02a4 size 172 */
void UI_BUTTON_NODE_MoveNode(const UI_BUTTON_NODE *pNode)
{
    int x, y;

    if (Node_GetCenter(pNode, &x, &y))
        SimulateTouchMove(x, y);
}

static int Node_IsActive(const UI_BUTTON_NODE *pNode)
{
    return pNode->pControl != NULL &&
           ControlObject_GetActive(pNode->pControl) == CONTROL_ACTIVE_ON;
}

/* 0x1f0350 size 236 */
void UI_BUTTON_GRAPH_MoveSkipInactive(UI_BUTTON_GRAPH *pGraph, UI_BUTTON_GRAPHMOVE fpMove)
{
    UI_BUTTON_NODE *pStart;
    UI_BUTTON_NODE *pLast;

    if (pGraph == NULL || fpMove == NULL || pGraph->pCurrent == NULL)
        return;
    pStart = pGraph->pCurrent;
    fpMove(pGraph);
    while (pGraph->pCurrent != NULL && pGraph->pCurrent != pStart &&
           !Node_IsActive(pGraph->pCurrent)) {
        pLast = pGraph->pCurrent;
        fpMove(pGraph);
        if (pGraph->pCurrent == pLast) /* the end of the row */
            break;
    }
    if (pGraph->pCurrent == pStart)
        return;
    if (pGraph->pCurrent != NULL) {
        if (Node_IsActive(pGraph->pCurrent))
            return;
        if (pGraph->fpOnDeselect != NULL)
            pGraph->fpOnDeselect(pGraph->pCurrent);
    }
    pGraph->pCurrent = pStart;
    if (pGraph->fpOnSelect != NULL)
        pGraph->fpOnSelect(pStart);
}

/* 0x1f04c4 size 20 */
void UI_BUTTON_NODE_LinkNodeUpDown(UI_BUTTON_NODE *pUpper, UI_BUTTON_NODE *pLower)
{
    if (pUpper != NULL && pLower != NULL) {
        pUpper->pDown = pLower;
        pLower->pUp = pUpper;
    }
}

/* 0x1f04d8 size 20 */
void UI_BUTTON_NODE_LinkNodeLeftRight(UI_BUTTON_NODE *pLeft, UI_BUTTON_NODE *pRight)
{
    if (pLeft != NULL && pRight != NULL) {
        pRight->pLeft = pLeft;
        pLeft->pRight = pRight;
    }
}

/* 0x1f04ec size 16 */
void UI_BUTTON_NODE_LinkNodeToUp(UI_BUTTON_NODE *pTarget, UI_BUTTON_NODE *pNode)
{
    if (pTarget != NULL && pNode != NULL)
        pNode->pUp = pTarget;
}

/* 0x1f04fc size 16 */
void UI_BUTTON_NODE_LinkNodeToDown(UI_BUTTON_NODE *pNode, UI_BUTTON_NODE *pTarget)
{
    if (pNode != NULL && pTarget != NULL)
        pNode->pDown = pTarget;
}

/* 0x1f050c size 16 */
void UI_BUTTON_NODE_LinkNodeToLeft(UI_BUTTON_NODE *pTarget, UI_BUTTON_NODE *pNode)
{
    if (pTarget != NULL && pNode != NULL)
        pNode->pLeft = pTarget;
}

/* 0x1f051c size 16 */
void UI_BUTTON_NODE_LinkNodeToRight(UI_BUTTON_NODE *pNode, UI_BUTTON_NODE *pTarget)
{
    if (pNode != NULL && pTarget != NULL)
        pNode->pRight = pTarget;
}
