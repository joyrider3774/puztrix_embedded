#ifndef CWORLDPARTS_H
#define CWORLDPARTS_H

#include "commonvars.h"
#include "cworldpart.h"

class CWorldPart;

class CWorldParts
{
 private:
 	//The first block (in Items order) on every cell, which is what GetItemFromPosPlayField answers,
 	//laid out again only when GridDirty says a position or the order changed since
 	CWorldPart *Grid[NrOfRows][NrOfCols];
 	bool GridDirty;
 	void Sort();
 	bool DisableSorting;
 	const uint8_t *TilesImage;
 	int LevelNumber;
 public:
    void AssignImage(const uint8_t *Image);
    const uint8_t* GetAssignedImage();
 	CWorldPart *Items[NrOfRows*NrOfCols];
 	int ItemCount;
 	int LevelCount;
 	int LevelMoves;
 	CWorldParts();
 	int GetLevel();
 	void SetLevel(int aLevelNumber);
 	void IncLevel();
 	void DecLevel();
 	void Add(CWorldPart *WorldPart);
 	void Move();
 	void Animate();
 	void Draw();
 	void Remove(int PlayFieldXin,int PlayFieldYin);
 	void Remove(int PlayFieldXin,int PlayFieldYin,int Type);
 	void RemoveAll();
	bool LoadLevel();
	bool IsMoving();
	void MoveDown();
	void MoveUp();
	void MoveLeft();
	void MoveRight();
	void SortY();
	bool CanMoveToLeft();
	bool CanMoveToRight();
	bool CanMoveToUp();
	bool CanMoveToDown();
	CWorldPart* GetItemFromPosPlayField(int PlayFieldXin,int PlayFieldYin);
 	//a block moved or the list changed order, see GetItemFromPosPlayField
 	void PositionsChanged() { GridDirty = true; }
 	~CWorldParts();
};

#endif
