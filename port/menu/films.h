// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2027 The vakantieracer contributors
// Additional attribution term under GPL section 7(b): see NOTICE.md
#ifndef MENU_FILMS_H
#define MENU_FILMS_H

#include <memory>

#include "forms.h"
#include "picture.h"

namespace menu
{

// The films: the intro is MPEG-1 with sound, those of the winners are AVI with Cinepak and have none.
class Film
{
public:
    virtual ~Film() {}
    // Starts the film over.
    virtual void Start() = 0;
    // Goes on to where the film should be now. True when there is a new picture.
    virtual bool Advance() = 0;
    virtual bool IsOver() const = 0;
    const Picture& GetPicture() const { return m_picture; }

protected:
    Picture m_picture;
};

// NULL when the port can't play it.
std::unique_ptr<Film> OpenFilm(const Bytes& file);

} // namespace menu

#endif
