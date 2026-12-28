pragma Singleton
import QtQuick

Item {
    id: root

    property alias robotoBold: robotoBold
    property alias robotoItalic: robotoItalic
    property alias roboto: roboto
    property alias robotoCondensed: robotoCondensed
    property alias robotoCondensedBold: robotoCondensedBold
    property alias robotoCondensedItalic: robotoCondensedItalic

    FontLoader {
        id: robotoBold
        source: "../../assets/fonts/Roboto-Bold.ttf"
    }

    FontLoader {
        id: robotoItalic
        source: "../../assets/fonts/Roboto-Italic.ttf"
    }

    FontLoader {
        id: roboto
        source: "../../assets/fonts/Roboto-Regular.ttf"
    }

    FontLoader {
        id: robotoCondensedBold
        source: "../../assets/fonts/Roboto_Condensed-Bold.ttf"
    }

    FontLoader {
        id: robotoCondensed
        source: "../../assets/fonts/Roboto_Condensed-Regular.ttf"
    }

    FontLoader {
        id: robotoCondensedItalic
        source: "../../assets/fonts/Roboto_Condensed-Italic.ttf"
    }
}
