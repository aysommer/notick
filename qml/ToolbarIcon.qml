import QtQuick

/*
 * Draws the toolbar symbols on a shared 16-pixel grid using the button color.
 */
Canvas {
    id: icon

    required property string symbol
    required property color ink

    width: 16
    height: 16
    onSymbolChanged: requestPaint()
    onInkChanged: requestPaint()

    onPaint: {
        const pen = getContext("2d")
        pen.clearRect(0, 0, width, height)
        pen.strokeStyle = ink
        pen.lineWidth = 1.4
        pen.lineCap = "round"
        pen.lineJoin = "round"
        pen.beginPath()

        switch (symbol) {
        case "read":
            pen.moveTo(8, 4)
            pen.quadraticCurveTo(5, 2, 1.5, 3)
            pen.lineTo(1.5, 12)
            pen.quadraticCurveTo(5, 11, 8, 13)
            pen.quadraticCurveTo(11, 11, 14.5, 12)
            pen.lineTo(14.5, 3)
            pen.quadraticCurveTo(11, 2, 8, 4)
            pen.lineTo(8, 13)
            break
        case "visual":
            pen.rect(2.5, 2.5, 11, 4)
            pen.rect(2.5, 9.5, 11, 4)
            break
        case "source":
            pen.moveTo(5, 4)
            pen.lineTo(1.5, 8)
            pen.lineTo(5, 12)
            pen.moveTo(11, 4)
            pen.lineTo(14.5, 8)
            pen.lineTo(11, 12)
            pen.moveTo(9, 3.5)
            pen.lineTo(7, 12.5)
            break
        case "outline":
            for (let y = 4; y <= 12; y += 4) {
                pen.moveTo(2.5, y)
                pen.lineTo(3, y)
                pen.moveTo(5.5, y)
                pen.lineTo(13.5, y)
            }
            break
        case "save":
            pen.moveTo(2.5, 2.5)
            pen.lineTo(10.5, 2.5)
            pen.lineTo(13.5, 5.5)
            pen.lineTo(13.5, 13.5)
            pen.lineTo(2.5, 13.5)
            pen.closePath()
            pen.rect(5, 2.5, 5, 4)
            pen.rect(5, 9.5, 6, 4)
            break
        case "close":
            pen.moveTo(4, 4)
            pen.lineTo(12, 12)
            pen.moveTo(12, 4)
            pen.lineTo(4, 12)
            break
        }
        pen.stroke()
    }
}
