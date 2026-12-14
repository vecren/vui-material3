import { Column, Row, Text, modifier, state } from "vui"
import { Button, LinearWavyProgressIndicator } from "vui/material3"

const goal = 8

export default function ReadingGoal() {
    const chapters = state(3)
    const count = chapters.value
    const card = modifier().clip(28).background(0xffffff).padding(24)

    return (
        <Column padding={24}>
            <Column gap={20} modifier={card}>
                <Column gap={6}>
                    <Text size={16}>Reading goal</Text>
                    <Text size={32}>{count === goal ? "Book finished!" : count + " of " + goal + " chapters"}</Text>
                </Column>
                <LinearWavyProgressIndicator label="Chapters read" progress={count / goal} extent={360} />
                <Row gap={8}>
                    <Button label="Next chapter" enabled={count < goal} onClick={() => chapters.value++} />
                    <Button label="Undo" variant="FilledTonal" enabled={count > 0} onClick={() => chapters.value--} />
                    <Button label="Reset" variant="Text" enabled={count > 0} onClick={() => chapters.value = 0} />
                </Row>
            </Column>
        </Column>
    )
}
