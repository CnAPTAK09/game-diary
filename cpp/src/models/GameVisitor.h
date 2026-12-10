#pragma once
// Патерн Visitor: дозволяє UI виконати дію, специфічну для конкретного типу
// запису (наприклад, запитати додаткові поля), без dynamic_cast і switch по типу.
// Подвійна диспетчеризація: entry.accept(visitor) → visitor.visit(конкретний тип).

class StoryGame;
class CompletionistGame;
class DroppedGame;

class GameVisitor {
public:
    virtual ~GameVisitor() = default;
    virtual void visit(StoryGame& game) = 0;
    virtual void visit(CompletionistGame& game) = 0;
    virtual void visit(DroppedGame& game) = 0;
};
