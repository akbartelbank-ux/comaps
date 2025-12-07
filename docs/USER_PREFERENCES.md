# User Preferences in CoMaps

User preferences allow map styles to dynamically adapt based on application settings at runtime. This enables features like toggling specific map elements or adjusting their rendering (eg different icons) based on user attributes (e.g., "user is driving an electric vehicle instead of a combustion engine one, and want to see highlighted charging stations instead of gas stations").

## List of available preferences

See `data/mapcss-dynamic.txt` for a list of available preferences.

## How to use user preferences

Preferences are accessed in MapCSS selectors using the `prefs:` prefix. The syntax is:

```css
[prefs:preference_name operator value]
```

### Supported Operators
- `=`: Equal
- `!=`: Not equal
- `<`: Less than
- `<=`: Less than or equal
- `>`: Greater than
- `>=`: Greater than or equal
- `!`: Is not set (boolean false or missing)

### Examples

** Note that some of the preferences used in examples below are not actually
available in CoMaps, but are used for illustration purposes. **

**Boolean toggle:**
```css
/* Highlight vegetarian restaurants if 'vegetarian' preference is enabled */
node|z12-[amenity=restaurant][cuisine=vegetarian][prefs:vegetarian] {
    icon-image: "restaurant-vegetarian-m.svg";
}
```

**String comparison:**
```css
/* Use a small fuel station icon for EV drivers */
node|z15-[amenity=fuel][prefs:engine_type=ev] {
    icon-image: "fuel_small.svg";
}
```

**Numeric comparison:**
```css
/* Set hiking trails to red if the user's hiking difficulty setting is low */
line|z14-[highway=path][sac_scale=difficult][prefs:hiking_difficulty<3] {
    color: red;
    dashes: 5, 5;
}
```

### Cascading styles and default values

It is sometimes useful to have a default style that is applied if the preference is not set.
A mapcss rule with a preference selector is more specific than a rule without a preference selector, so it will override a rule without a preference selector.

```css
/* by default, difficult hiking trails are orange */
line|z14-[highway=path][sac_scale=difficult] {
    color: orange;
    dashes: 5, 5;
}

/* Set hiking trails to red if the user's hiking difficulty setting is low */
line|z14-[highway=path][sac_scale=difficult][prefs:max_hiking_difficulty<3] {
    color: red;
    dashes: 5, 5;
}
```

## How to create a new user preference

To introduce a new user preference that can be controlled by the application and used in styles:

1.  **Register the preference**:

    Add the full preference name (including `prefs:` prefix) to
    `data/mapcss-dynamic.txt`. This file tells the style compiler that this tag
    is a dynamic runtime variable.

    *File: `data/mapcss-dynamic.txt`*
    ```text
    ...
    prefs:new_preference_name
    ```

2.  **Use it in MapCSS**:
    Add rules using your new preference in your `.mapcss` files.

    ```css
    area[prefs:new_preference_name=dark_mode] {
        fill-color: #333333;
    }
    ```

3.  **Set the value in the Application**:

    Ensure the application logic sets the corresponding setting value using the
    platform's settings API (e.g., `settings::Set("new_preference_name", value)`
    in C++). The map renderer will automatically pick up this value during
    runtime evaluation.
